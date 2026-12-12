import unittest
from verify_deployment_approval import verify, WORKFLOW_NAME, WORKFLOW_PATH, ARTIFACT_NAME

COMMIT = "a" * 40
REPO = "larbob1/Lards-Speedometer"


class ApprovalTests(unittest.TestCase):
    def setUp(self):
        self.approval = {"schema": 1, "approved": True, "source_commit": COMMIT,
                         "ci_run_id": 123, "artifact_id": 456,
                         "artifact_sha256": "b" * 64, "manifest_sha256": "c" * 64}
        self.run = {"id": 123, "head_sha": COMMIT, "head_branch": "Dev",
                    "head_repository": {"full_name": REPO}, "event": "push",
                    "status": "completed", "conclusion": "success",
                    "name": WORKFLOW_NAME, "path": WORKFLOW_PATH}
        self.artifact = {"id": 456, "name": ARTIFACT_NAME, "expired": False,
                         "digest": "sha256:" + "b" * 64, "size_in_bytes": 1234}

    def check(self):
        return verify(self.approval, self.run, [self.artifact], REPO, COMMIT, 123)

    def test_approved(self):
        self.assertEqual(self.check()["manifest_sha256"], "c" * 64)

    def test_default_denied(self):
        self.approval["approved"] = False
        with self.assertRaises(ValueError):
            self.check()

    def test_wrong_reviewed_commit(self):
        self.approval["source_commit"] = "d" * 40
        with self.assertRaises(ValueError):
            self.check()

    def test_failed_run(self):
        self.run["conclusion"] = "failure"
        with self.assertRaises(ValueError):
            self.check()

    def test_wrong_workflow(self):
        self.run["name"] = "Web designer port checks"
        with self.assertRaises(ValueError):
            self.check()

    def test_fork(self):
        self.run["head_repository"] = {"full_name": "other/repo"}
        with self.assertRaises(ValueError):
            self.check()

    def test_metadata_artifact(self):
        self.artifact["name"] = "qt-source-rebuild-evidence"
        with self.assertRaises(ValueError):
            self.check()

    def test_expired(self):
        self.artifact["expired"] = True
        with self.assertRaises(ValueError):
            self.check()

    def test_changed_artifact_digest(self):
        self.artifact["digest"] = "sha256:" + "e" * 64
        with self.assertRaises(ValueError):
            self.check()

    def test_missing_manifest_digest(self):
        self.approval["manifest_sha256"] = None
        with self.assertRaises(ValueError):
            self.check()

    def test_duplicate_site(self):
        with self.assertRaises(ValueError):
            verify(self.approval, self.run, [self.artifact, self.artifact], REPO, COMMIT, 123)


if __name__ == "__main__":
    unittest.main()
