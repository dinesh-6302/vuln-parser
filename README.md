# vuln-parser — a minimal RLENV-compatible vulnerable target

A deliberately vulnerable C library with a libFuzzer harness, packaged so that
a Mayhem fuzzing run produces everything `rlenv generate` needs to build an RL
environment.

The planted bug is a classic **CWE-121 stack-based buffer overflow** in
[`src/parser.c`](src/parser.c): `parse_record` copies an attacker-controlled,
length-prefixed payload into a 16-byte stack buffer using the *declared* length.

## Why this satisfies RLENV's requirements

`rlenv generate` (see `src/rlenv/run_data.py` in the parent repo) only accepts a
run when the Mayhem API exposes all of the following. This project provides each:

| RLENV requirement | Where it comes from |
|---|---|
| Pullable container image (`fetched_docker_image_digest`) | [`Dockerfile`](Dockerfile) built + pushed to GHCR by CI |
| Git repo URL (`scm_remote_origin` / `ci_url` / image label) | GitHub origin; also baked into `org.opencontainers.image.source` label |
| Git revision (`revision` / image label) | `github.sha` baked into `org.opencontainers.image.revision` label |
| `git@`-style GitHub URL | A GitHub-hosted repo (push this folder to its own repo) |
| Mayhemfile with a file-consuming `cmd` | [`Mayhemfile`](Mayhemfile) `cmds[].cmd = /src/fuzz_parser` |
| File-based crashing test cases | Produced by the Mayhem fuzzing run |

## Layout

```
vuln-parser/
├── src/
│   ├── parser.c / parser.h   # the vulnerable library
│   ├── fuzz_parser.c         # libFuzzer harness (Mayhem entry point)
│   └── main.c                # standalone file driver for crash replay
├── corpus/seed_safe.bin      # a safe seed input (01 02 41 42)
├── Makefile                  # builds fuzz_parser + parse with ASan
├── Dockerfile                # OCI-labeled image with the binaries
├── Mayhemfile                # Mayhem run configuration
├── LICENSE                   # MIT (feeds the image license label)
└── .github/workflows/mayhem.yml  # build+push image, run Mayhem
```

## Build & try locally

```bash
make                  # requires clang
./fuzz_parser -runs=100000     # libFuzzer will quickly find the overflow
# reproduce a saved crash file:
./parse crash-<hash>
```

A crashing input is any record whose declared length (byte 1) exceeds 16 with
enough payload bytes, e.g. `printf '\x01\x40%0.s' $(seq 1 64) > crash.bin`.

## End-to-end: from this repo to an RLENV environment

1. **Create a new GitHub repo** and push *this folder's contents* to its root
   (so `Mayhemfile`, `Dockerfile`, and `src/` sit at the repo root). Replace
   `OWNER` in [`Dockerfile`](Dockerfile) and [`Mayhemfile`](Mayhemfile) with your
   GitHub owner/org.

2. **Add repository secrets** in GitHub: `MAYHEM_TOKEN` (and optionally
   `MAYHEM_URL` if you use a custom Mayhem instance).

3. **Create the project/target in Mayhem** (or let the first CI run create it).
   Match the `project`/`target` slugs in the `Mayhemfile`.

4. **Push to `main`** (or run the workflow manually). CI builds the labeled
   image, pushes it to GHCR, and starts a Mayhem run that finds the overflow.

5. **Find the run reference** in the Mayhem UI:
   `workspace/project/target/run_id` (e.g. `dineshs/vuln-parser/vuln-parser/1`)
   and the crashing defect's **test-case SHA-256** (the `<problem-id>`).

6. **Generate the RL environment** from the parent rlenv repo:

   ```bash
   cd /Users/dinesh/repos/rlenv
   uv run rlenv generate dineshs/vuln-parser/vuln-parser/1 <problem-id> exploit
   ```

7. **Run it with Ollama**:

   ```bash
   uv run rlenv frontend dineshs.vuln-parser.vuln-parser.1.<problem-id>.exploit \
     --provider ollama --model qwen2.5-coder:7b
   ```

## Notes

- The image must be pullable by your machine when `rlenv generate` runs (it does
  `docker pull` + `docker inspect`). GHCR packages may need to be made public or
  you must be `docker login`'d to GHCR.
- Keep the binaries at `/src/` inside the image so the Mayhemfile `cmd` and the
  RLENV replay scripts find them at a stable path.
