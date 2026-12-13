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
  --from-literal=OBJECT_STORAGE_ACCESS_KEY_ID='<access-key-id>' \
  --from-literal=OBJECT_STORAGE_SECRET_ACCESS_KEY='<secret-access-key>' \
  --from-literal=GOOGLE_CLIENT_ID='<google-client-id>' \
  --from-literal=GOOGLE_CLIENT_SECRET='<google-client-secret>' \
  --from-literal=SMTP_USER='<oci-smtp-user>' \
  --from-literal=SMTP_PASSWORD='<oci-smtp-password>' \
  --from-literal=JWT_SECRET="$(openssl rand -hex 32)" \
  --from-literal=OWNER_SEED_PASSWORD='<strong-owner-password>'
# PERSISTENCE: create the database volume BEFORE the backend pod.
kubectl apply -f deploy/k8s/db-pvc.yaml
kubectl apply -f deploy/k8s/backend-deployment.yaml
kubectl apply -f deploy/k8s/db-backup-cronjob.yaml
kubectl apply -f deploy/k8s/frontend-deployment.yaml
kubectl apply -f deploy/k8s/caddy-ingress.yaml
```

Non-secret SPEC §3 vars (`APP_URL`, `CADDY_*`, `DATABASE_PATH`, Object Storage/SMTP config,
`GOOGLE_REDIRECT_URI`, `JWT_ISSUER`, `JWT_ACCESS_TTL`, `OWNER_SEED_EMAIL`) live in
`configmap.yaml`. Secrets (`JWT_SECRET`, `OWNER_SEED_PASSWORD`, OAuth client secret,
SMTP password, S3 access key/secret) live only in the `viazbastion-secrets` Secret. The
backend Deployment pulls both via `envFrom` (`configMapRef: viazbastion-config` +
`secretRef: viazbastion-secrets`).

## Database persistence (SQLite on a PVC)

The backend is a **single-writer** SQLite application: the database is one file
(`DATABASE_PATH=/data/viazbastion.db`) on the `viazbastion-db` PersistentVolumeClaim
(2Gi, `ReadWriteOnce`, K3s default `local-path` StorageClass) mounted at `/data`.

- **Exactly one backend pod** may open the file. `replicas: 1` plus
  `strategy: Recreate` are mandatory — a second pod or a RollingUpdate would put two
  processes on the same SQLite file and corrupt it. Do not scale the backend up.
- The volume **must** be present and writable. The backend exits with
  "unable to open database file" when `DATABASE_PATH`'s directory is not a writable
  mounted volume, so `db-pvc.yaml` is applied before the Deployment. The pod's
  `fsGroup: 10001` makes the mount writable for the non-root user (10001);
  `readOnlyRootFilesystem: true` still holds because only `/data` (PVC), `/app/logs`
  and `/tmp` (emptyDir) are writable.
- WAL mode means the DB directory also holds `viazbastion.db-wal` / `-shm`.
- **Never delete the PVC** while data matters; `kubectl delete pvc viazbastion-db`
  destroys the database along with the local-path volume.

### Backups

`deploy/k8s/db-backup-cronjob.yaml` runs daily at 03:15 UTC, mounts the same
`viazbastion-db` claim read-write, and takes an online snapshot with
`sqlite3 /data/viazbastion.db ".backup /data/backups/viazbastion-<date>.db"`
(consistent on a live WAL database). Each run checks `PRAGMA integrity_check`, then
deletes snapshots older than 7 days. Inspect them with:

```bash
kubectl -n viazbastion exec deploy/backend -- ls -lh /data/backups
kubectl -n viazbastion create job --from=cronjob/viazbastion-db-backup db-backup-now
```

Restore: scale the backend to 0, copy the snapshot over the live file **on the same
volume**, remove stale `-wal`/`-shm` files, then scale back to 1.

Prerequisites: the K3s bundled Traefik service must not claim ports 80/443
(disable it or leave this Service as the only LoadBalancer), and the VM firewall
/ OCI security list must allow TCP 80 and 443 while No-IP DDNS points
`viazbastion.ddns.net` at the public IP.

## Verification

```bash
kubectl apply --dry-run=client -f deploy/k8s/
trivy config deploy/
kubectl -n viazbastion get pods,svc,pvc
curl -fsS https://viazbastion.ddns.net/api/health
```

Probes: backend readiness/liveness hit `GET /api/health`; frontend and Caddy
serve `/`. All containers run non-root (10001), drop ALL capabilities, use the
`RuntimeDefault` seccomp profile, and mount a read-only root filesystem with
`emptyDir` scratch volumes.
