# syntax=docker/dockerfile:1.7
# ViazBastion backend image: multi-stage C++20 + Drogon build -> slim non-root runtime.
#
# Build context is the REPOSITORY ROOT (the build needs src/backend/):
#   docker build -f deploy/docker/backend.Dockerfile -t viaz-bastion/backend:1.0.0 .
#
# The runtime image contains no toolchain, no secrets, and no source tree; all
# configuration is injected from Kubernetes ConfigMap/Secret env vars (SPEC §3).

# ---------- Stage 1: build Drogon + the application ----------
FROM ubuntu:24.04 AS builder

ARG DROGON_VERSION=v1.9.11

# Distro packages are intentionally not version-pinned: the pinned ubuntu:24.04
# base + apt security updates are the patching channel (rebuild to refresh).
# hadolint ignore=DL3008
RUN apt-get update \
    && DEBIAN_FRONTEND=noninteractive apt-get install -y --no-install-recommends \
        build-essential \
        ca-certificates \
        cmake \
        git \
        libbrotli-dev \
        libc-ares-dev \
        libjsoncpp-dev \
        libsqlite3-dev \
        libssl-dev \
        uuid-dev \
        zlib1g-dev \
    && rm -rf /var/lib/apt/lists/*

# Drogon is not packaged for Ubuntu 24.04, so build it from a pinned tag.
RUN git clone --depth 1 --branch "${DROGON_VERSION}" \
        --recurse-submodules --shallow-submodules \
        https://github.com/drogonframework/drogon.git /tmp/drogon \
    && cmake -S /tmp/drogon -B /tmp/drogon/build \
        -DCMAKE_BUILD_TYPE=Release \
        -DCMAKE_INSTALL_PREFIX=/usr/local \
        -DBUILD_CTL=OFF \
        -DBUILD_EXAMPLES=OFF \
        -DBUILD_TESTING=OFF \
        -DBUILD_MYSQL=OFF \
        -DBUILD_POSTGRESQL=OFF \
        -DBUILD_REDIS=OFF \
        -DBUILD_SQLITE=OFF \
        -DBUILD_YAML_CONFIG=OFF \
    && cmake --build /tmp/drogon/build --parallel "$(nproc)" \
    && cmake --install /tmp/drogon/build \
    && rm -rf /tmp/drogon

WORKDIR /src
COPY src/backend/ ./

RUN cmake -S . -B build \
        -DCMAKE_BUILD_TYPE=Release \
        -DCMAKE_CXX_FLAGS_RELEASE="-O2 -DNDEBUG -fstack-protector-strong -D_FORTIFY_SOURCE=3" \
    && cmake --build build --parallel "$(nproc)" \
    && mkdir -p /out \
    && cp build/viaz-bastion /out/viaz-bastion

# ---------- Stage 2: minimal runtime ----------
FROM ubuntu:24.04 AS runtime

# Runtime shared libraries only (matches the Ubuntu 24.04 builder ABI).
# hadolint ignore=DL3008
RUN apt-get update \
    && DEBIAN_FRONTEND=noninteractive TZ=Etc/UTC apt-get install -y --no-install-recommends \
        ca-certificates \
        libbrotli1 \
        libc-ares2 \
        libjsoncpp25 \
        libsqlite3-0 \
        libssl3t64 \
        libuuid1 \
        libstdc++6 \
        passwd \
        tzdata \
        zlib1g \
    && rm -rf /var/lib/apt/lists/*

# Unprivileged runtime identity. 10001 matches the Kubernetes securityContext.
RUN groupadd --gid 10001 app \
    && useradd --uid 10001 --gid app --no-create-home \
        --home-dir /app --shell /usr/sbin/nologin app

WORKDIR /app

COPY --from=builder --chown=10001:10001 /out/viaz-bastion /app/viaz-bastion
COPY --chown=10001:10001 src/backend/config.json /app/config.json

# Drogon writes ./logs and pre-creates ./uploads/tmp (relative to WORKDIR);
# keep both writable for the non-root user (pod mounts these as emptyDir).
RUN mkdir -p /app/logs /app/uploads \
    && chown 10001:10001 /app/logs /app/uploads

ENV APP_URL=https://viazbastion.ddns.net

USER 10001:10001
EXPOSE 8080

# Probes live in the Kubernetes manifest (GET /api/health).
ENTRYPOINT ["/app/viaz-bastion"]
