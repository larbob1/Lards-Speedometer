"""Verify the exact approved Pages candidate, never authorize a release."""
import argparse
import json
import re
from pathlib import Path

WORKFLOW_NAME = "Web designer source rebuild"
WORKFLOW_PATH = ".github/workflows/web-source-rebuild.yml"
ARTIFACT_NAME = "speedo-web-designer-site"


def verify(approval, run, artifacts, repository, commit, run_id):
    if approval.get("schema") != 1 or approval.get("approved") is not True:
        raise ValueError("Distribution approval is absent")
    if not re.fullmatch(r"[0-9a-f]{40}", commit) or type(run_id) is not int or run_id <= 0:
        raise ValueError("Invalid candidate identity")
    if approval.get("source_commit") != commit or approval.get("ci_run_id") != run_id:
        raise ValueError("Candidate does not match committed approval")
    digest = approval.get("manifest_sha256")
    if not isinstance(digest, str) or not re.fullmatch(r"[0-9a-f]{64}", digest):
        raise ValueError("Missing approved site manifest digest")
    if (run.get("id") != run_id or run.get("head_sha") != commit
            or run.get("head_branch") != "Dev"
            or (run.get("head_repository") or {}).get("full_name") != repository
            or run.get("event") != "push" or run.get("status") != "completed"
            or run.get("conclusion") != "success" or run.get("name") != WORKFLOW_NAME
            or run.get("path", "").split("@")[0] != WORKFLOW_PATH):
        raise ValueError("CI identity or result is not approved")
    artifact_id = approval.get("artifact_id")
    artifact_digest = approval.get("artifact_sha256")
    if type(artifact_id) is not int or artifact_id <= 0 or not isinstance(artifact_digest, str) or not re.fullmatch(r"[0-9a-f]{64}", artifact_digest):
        raise ValueError("Missing exact approved artifact identity")
    candidates = [a for a in artifacts if a.get("name") == ARTIFACT_NAME]
    if len(candidates) != 1:
        raise ValueError("Expected exactly one production site artifact")
    artifact = candidates[0]
    if (artifact.get("id") != artifact_id or artifact.get("expired") is not False
            or artifact.get("digest") != "sha256:" + artifact_digest
            or type(artifact.get("size_in_bytes")) is not int
            or artifact["size_in_bytes"] <= 0):
        raise ValueError("Artifact identity differs or artifact expired")
    return {"artifact_id": artifact_id, "artifact_sha256": artifact_digest,
            "manifest_sha256": digest}


def main():
    p = argparse.ArgumentParser()
    for arg in ("approval", "run", "artifacts"):
        p.add_argument(arg, type=Path)
    p.add_argument("repository")
    p.add_argument("commit")
    p.add_argument("run_id", type=int)
    args = p.parse_args()
    try:
        result = verify(json.loads(args.approval.read_text()), json.loads(args.run.read_text()),
                        json.loads(args.artifacts.read_text())["artifacts"],
                        args.repository, args.commit, args.run_id)
    except (ValueError, KeyError, TypeError) as exc:
        p.exit(1, f"Deployment blocked: {exc}\n")
    print(json.dumps(result))


if __name__ == "__main__":
    main()
