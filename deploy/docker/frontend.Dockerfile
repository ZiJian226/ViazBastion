# syntax=docker/dockerfile:1.7
# ViazBastion frontend image: Vite/TypeScript build -> Caddy static file server.
#
# Build context is the REPOSITORY ROOT:
#   docker build -f deploy/docker/frontend.Dockerfile -t viaz-bastion/frontend:1.0.0 .
#
# The image serves the compiled SPA over plain HTTP on :8080; TLS and the
# /api/* reverse proxy are handled by the Caddy ingress (deploy/k8s).

# ---------- Stage 1: compile the SPA ----------
FROM node:22.20.0-alpine AS builder

WORKDIR /app

# Dependencies first for layer caching. A lockfile is preferred; until one is
# committed, `npm install` keeps the image buildable.
COPY src/frontend/package.json ./
RUN npm install --no-audit --no-fund

COPY src/frontend/ ./
RUN npm run build

# ---------- Stage 2: static runtime ----------
FROM caddy:2.10.0-alpine AS runtime

ENV XDG_DATA_HOME=/data \
    XDG_CONFIG_HOME=/config

COPY deploy/docker/Caddyfile /etc/caddy/Caddyfile
COPY --from=builder /app/dist /srv

# Caddy keeps state under XDG_DATA_HOME/XDG_CONFIG_HOME; the pod mounts emptyDirs.
RUN mkdir -p /data/caddy /config/caddy \
    && chown -R 10001:10001 /data /config /srv

# The official Caddy binary ships with the cap_net_bind_service file capability
# (setcap +ep). Under a hardened pod (drop ALL capabilities,
# allowPrivilegeEscalation:false, RuntimeDefault seccomp) the kernel refuses to
# exec a binary carrying file caps it may not acquire -> "operation not
# permitted". We serve on unprivileged :8080, so strip the file cap entirely.
RUN setcap -r /usr/bin/caddy 2>/dev/null || true

USER 10001:10001
EXPOSE 8080

ENTRYPOINT ["caddy"]
CMD ["run", "--config", "/etc/caddy/Caddyfile", "--adapter", "caddyfile"]
