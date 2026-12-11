# ViazBastion — Deployment

Target: Oracle Cloud Always Free VM running K3s (ARCHITECTURE §1), Docker images
built from the repository root, Caddy ingress with automatic Let's Encrypt TLS
for `viazbastion.ddns.net`.

## Images

```bash
# Context is the repository root; the .dockerignore keeps secrets/VCS out.
docker build -f deploy/docker/backend.Dockerfile  -t viaz-bastion/backend:1.0.0  .
docker build -f deploy/docker/frontend.Dockerfile -t viaz-bastion/frontend:1.0.0 .
```

Tag and push to the registry referenced by the Deployments
(`deploy/k8s/*-deployment.yaml`), then update the image reference there.

## Cluster

```bash
kubectl apply -f deploy/k8s/namespace.yaml
kubectl apply -f deploy/k8s/configmap.yaml
# Secret is created out-of-band — never apply secrets.example.yaml:
kubectl -n viazbastion create secret generic viazbastion-secrets \
  --from-literal=OCI_NOSQL_COMPARTMENT_ID='<compartment-ocid>' \
  --from-literal=OBJECT_STORAGE_ACCESS_KEY_ID='<access-key-id>' \
  --from-literal=OBJECT_STORAGE_SECRET_ACCESS_KEY='<secret-access-key>' \
  --from-literal=GOOGLE_CLIENT_ID='<google-client-id>' \
  --from-literal=GOOGLE_CLIENT_SECRET='<google-client-secret>' \
  --from-literal=SMTP_USER='<oci-smtp-user>' \
  --from-literal=SMTP_PASSWORD='<oci-smtp-password>' \
  --from-literal=JWT_SECRET="$(openssl rand -hex 32)" \
  --from-literal=OWNER_SEED_PASSWORD='<strong-owner-password>'
kubectl apply -f deploy/k8s/backend-deployment.yaml
kubectl apply -f deploy/k8s/frontend-deployment.yaml
kubectl apply -f deploy/k8s/caddy-ingress.yaml
```

Non-secret SPEC §3 vars (`APP_URL`, `CADDY_*`, NoSQL/Storage/SMTP config, `GOOGLE_REDIRECT_URI`,
`JWT_ISSUER`, `JWT_ACCESS_TTL`, `OWNER_SEED_EMAIL`) live in `configmap.yaml`. Secrets
(`JWT_SECRET`, `OWNER_SEED_PASSWORD`, OAuth client secret, SMTP password, S3 secret key,
NoSQL compartment OCID) live only in the `viazbastion-secrets` Secret. The backend Deployment
pulls both via `envFrom` (`configMapRef: viazbastion-config` + `secretRef: viazbastion-secrets`).

Prerequisites: the K3s bundled Traefik service must not claim ports 80/443
(disable it or leave this Service as the only LoadBalancer), and the VM firewall
/ OCI security list must allow TCP 80 and 443 while No-IP DDNS points
`viazbastion.ddns.net` at the public IP.

## Verification

```bash
kubectl apply --dry-run=client -f deploy/k8s/
trivy config deploy/
kubectl -n viazbastion get pods,svc
curl -fsS https://viazbastion.ddns.net/api/health
```

Probes: backend readiness/liveness hit `GET /api/health`; frontend and Caddy
serve `/`. All containers run non-root (10001), drop ALL capabilities, use the
`RuntimeDefault` seccomp profile, and mount a read-only root filesystem with
`emptyDir` scratch volumes.
