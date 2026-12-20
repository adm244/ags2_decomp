import importlib.util
import json
import pathlib
import tempfile
import unittest
from unittest.mock import patch


ROOT = pathlib.Path(__file__).resolve().parents[1]


def load_module(name, path):
    spec = importlib.util.spec_from_file_location(name, path)
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


gate_report = load_module(
    "check_gate_report", ROOT / "tools" / "check_gate_report.py"
)
parasite_bulk = load_module(
    "parasite_bulk", ROOT / "tools" / "parasite_bulk.py"
)


class GateReportTests(unittest.TestCase):
    def report(self):
        return {
            "total": 3,
            "engine_functions": 2,
            "counts": {"match": 2, "not_in_objects": 1},
            "results": [
                {"name": "a", "start": 10, "end": 11, "status": "match"},
                {"name": "b", "start": 20, "end": 21, "status": "match"},
                {"name": "c", "start": 30, "end": 31, "status": "not_in_objects"},
            ],
        }

    def test_accepts_consistent_report_and_exact_baseline(self):
        problems, summary = gate_report.validate(self.report(), 2, True)
        self.assertEqual(problems, [])
        self.assertEqual(summary["matches"], 2)

    def test_rejects_regression_against_exact_baseline(self):
        report = self.report()
        report["results"][1]["status"] = "mismatch"
        report["counts"]["mismatch"] = 1
        problems, _ = gate_report.validate(report, 2, True)
        self.assertTrue(any("expected 2 matches" in item for item in problems))
        self.assertTrue(any("zero mismatches" in item for item in problems))

    def test_rejects_truncated_symbol_list(self):
        report = self.report()
        report["results"].pop()
        report["counts"]["not_in_objects"] = 0
        report["total"] = len(report["results"])
        problems, _ = gate_report.validate(
            report, 2, True, expected_total=3, expected_engine_functions=2
        )
        self.assertTrue(any("expected 3 total symbols" in item for item in problems))

    def test_rejects_inconsistent_or_duplicate_rows(self):
        report = self.report()
        report["results"][1]["name"] = "a"
        report["results"][1]["start"] = 10
        report["results"][1]["end"] = 11
        problems, _ = gate_report.validate(report, None, False)
        self.assertTrue(any("duplicate result identity" in item for item in problems))

    def test_rejects_malformed_types_without_crashing(self):
        report = self.report()
        report["total"] = True
        report["results"][0]["start"] = []
        report["results"][0]["status"] = {}
        problems, _ = gate_report.validate(report, None, False)
        self.assertTrue(any("start/end" in item for item in problems))
        self.assertTrue(any("unknown status" in item for item in problems))
        self.assertTrue(any("total must be" in item for item in problems))

    def test_accepts_numeric_string_offsets(self):
        report = self.report()
        report["results"][0]["start"] = "10"
        report["results"][0]["end"] = "11"
        problems, _ = gate_report.validate(report, None, False)
        self.assertEqual(problems, [])


class SecretTransportTests(unittest.TestCase):
    def test_gemini_key_uses_header_not_url(self):
        calls = []

        class Response:
            status = 200
            headers = {}

            def __enter__(self):
                return self

            def __exit__(self, *_args):
                return False

            def read(self):
                return b'{"candidates":[{"content":{"parts":[{"text":"ok"}]}}]}'

        def fake_urlopen(request, timeout):
            calls.append((request, timeout))
            return Response()

        with patch.dict("os.environ", {"TEST_GEMINI_KEY": "secret-value"}):
            provider = parasite_bulk.Provider(
                "gemini-test",
                "gemini",
                "https://example.test/v1beta/models",
                "test-model",
                ("TEST_GEMINI_KEY",),
                1.0,
                1,
                1,
            )
            with patch.object(parasite_bulk.urllib.request, "urlopen", fake_urlopen):
                result = parasite_bulk.call_provider(provider, "prompt")

        self.assertTrue(result["ok"])
        request, _timeout = calls[0]
        self.assertNotIn("secret-value", request.full_url)
        headers = {key.lower(): value for key, value in request.header_items()}
        self.assertEqual(headers["x-goog-api-key"], "secret-value")


if __name__ == "__main__":
    unittest.main()
