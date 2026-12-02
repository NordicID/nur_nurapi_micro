# Sourced by the build_*.sh scripts in the repository root.

root="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
# Git Bash on Windows: docker needs a Windows path (C:/...) for the bind mount.
host_root="$(cd "$root" && (pwd -W 2>/dev/null || pwd))"

# Usage: run_in_docker <env> <shell command> [extra docker run args...]
# Builds image from docker/<env>.Dockerfile and runs the command with the repo mounted at /work.
run_in_docker() {
    local env="$1" cmd="$2"
    shift 2
    local image="nurmicroapi-$env"
    docker build -t "$image" -f "$root/docker/$env.Dockerfile" "$root/docker"
    MSYS_NO_PATHCONV=1 docker run --rm \
        -v "$host_root:/work" -w /work \
        --user "$(id -u):$(id -g)" -e HOME=/tmp \
        "$@" "$image" sh -c "$cmd"
}
