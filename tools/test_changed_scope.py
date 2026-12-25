# SPDX-FileCopyrightText: 2026 Paul Woisard
# SPDX-License-Identifier: GPL-3.0-or-later
"""The decision of the CI `scope` job: documentation only, or the full CI."""
import io
import pathlib
import re
import sys
import unittest
from unittest import mock

ROOT = pathlib.Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / "tools" / "ci"))
import changed_scope as scope  # noqa: E402


class Decision(unittest.TestCase):
    def test_markdown_files_anywhere_are_documentation_only(self) -> None:
        self.assertTrue(scope.docs_only(["ROADMAP.md", "README.fr.md", "tools/packaging/README.md"]))

    def test_everything_under_docs_is_documentation_only(self) -> None:
        self.assertTrue(scope.docs_only(["docs/KEYS_FX.md", "docs/protocol/capture.txt"]))

    def test_one_source_file_among_documents_runs_the_full_ci(self) -> None:
        self.assertFalse(scope.docs_only(["ROADMAP.md", "daemon/LightingController.cpp"]))

    def test_build_ci_and_tool_files_run_the_full_ci(self) -> None:
        for path in ("CMakeLists.txt", "cmake/Options.cmake", ".github/workflows/ci.yml", "tools/check.py",
                     "tools/ci/changed_scope.py", "REUSE.toml", ".clang-tidy", "tests/lsan.supp", "data/devices/x.json"):
            self.assertFalse(scope.docs_only(["ROADMAP.md", path]), path)

    def test_the_website_is_not_documentation_for_the_required_checks(self) -> None:
        self.assertFalse(scope.docs_only(["site/install.html"]))

    def test_a_file_that_is_not_known_runs_the_full_ci(self) -> None:
        self.assertFalse(scope.docs_only(["notes.txt"]))
        self.assertFalse(scope.docs_only(["LICENSES/GPL-3.0-or-later.txt"]))

    def test_an_empty_list_runs_the_full_ci(self) -> None:
        self.assertFalse(scope.docs_only([]))

    def test_a_file_moved_out_of_the_code_into_the_docs_is_not_documentation_only(self) -> None:
        # The API gives the new name as `filename` and the old one as `previous_filename`: the CI lists both.
        self.assertFalse(scope.docs_only(["docs/old-note.md", "daemon/Old.cpp"]))

    def test_odd_names_run_the_full_ci(self) -> None:
        for path in ("docs/../CMakeLists.txt", "/etc/passwd.md", "docs//x.md", "./docs/x.md", "docs\\x.md", "x.MD", ".md/../a.cpp"):
            self.assertFalse(scope.docs_only([path]), path)

    def test_a_list_as_long_as_the_api_limit_may_be_cut_short_and_runs_the_full_ci(self) -> None:
        paths = [f"docs/note{number}.md" for number in range(scope.API_FILE_LIMIT)]
        self.assertFalse(scope.docs_only(paths))
        self.assertTrue(scope.docs_only(paths[:-1]))


class CommandLine(unittest.TestCase):
    def run_main(self, text: str) -> str:
        out = io.StringIO()
        with mock.patch.object(sys, "stdin", io.StringIO(text)), mock.patch.object(sys, "stdout", out), mock.patch.object(sys, "stderr", io.StringIO()):
            self.assertEqual(scope.main(), 0)
        return out.getvalue().strip()

    def test_documents_only_prints_true(self) -> None:
        self.assertEqual(self.run_main("ROADMAP.md\r\ndocs/A.md\n\n"), "docs_only=true")

    def test_one_other_file_prints_false(self) -> None:
        self.assertEqual(self.run_main("ROADMAP.md\ntests/test_a.cpp\n"), "docs_only=false")

    def test_nothing_on_the_input_prints_false(self) -> None:
        self.assertEqual(self.run_main(""), "docs_only=false")


def steps_of(job: str, text: str) -> dict[str, str]:
    """The text of each named step of one job of the CI file. Not YAML in general: the layout of this file."""
    start = text.index(f"\n  {job}:\n")
    following = re.search(r"\n  [a-z-]+:\n", text[start + 1:])
    block = text[start: start + 1 + following.start()] if following else text[start:]
    steps: dict[str, str] = {}
    for part in re.split(r"\n      - ", block)[1:]:
        named = re.search(r"name: ([^\n]+)", part)
        if named:
            steps[named.group(1).strip()] = part
    return steps


class CiFile(unittest.TestCase):
    SKIP = "needs.scope.outputs.docs_only != 'true'"

    def setUp(self) -> None:
        self.ci = (ROOT / ".github" / "workflows" / "ci.yml").read_text()

    def test_the_three_required_checks_keep_their_names_and_are_never_skipped_as_whole_jobs(self) -> None:
        self.assertIn("name: ${{ matrix.name }}", self.ci)
        self.assertIn("- name: GCC", self.ci)
        self.assertIn("- name: Clang + ASan/UBSan", self.ci)
        self.assertIn("\n  lint:\n", self.ci)
        # A job skipped as a whole would stand for nothing under its required name: only steps are skipped.
        for job in ("build-test", "clang-tidy"):
            block = self.ci[self.ci.index(f"\n  {job}:\n"):]
            head = block[: block.index("    steps:")]
            self.assertIn("needs: scope", head)
            self.assertIn("if: ${{ !cancelled() }}", head)

    def test_the_heavy_steps_are_skipped_for_documentation_only(self) -> None:
        for job, names in (("build-test", ("Install dependencies", "Configure", "Build", "Test")),
                           ("clang-tidy", ("Install dependencies", "Configure", "Build (generates moc files)", "clang-tidy"))):
            steps = steps_of(job, self.ci)
            for name in names:
                self.assertIn(name, steps)
                self.assertIn(self.SKIP, steps[name], f"{job}: {name}")

    def test_every_fuzz_step_is_skipped_for_documentation_only_and_still_needs_the_fuzz_flag(self) -> None:
        fuzz = {name: text for name, text in steps_of("build-test", self.ci).items() if name.startswith("Fuzz")}
        self.assertEqual(len(fuzz), 5)
        for name, text in fuzz.items():
            self.assertIn(self.SKIP, text, name)
            self.assertIn("contains(matrix.flags, 'GALLEON_FUZZ')", text, name)

    def test_the_quick_checks_of_lint_always_run(self) -> None:
        steps = steps_of("lint", self.ci)
        for name in ("qmllint", "Decisions of tools/check.py", "REUSE licensing"):
            self.assertIn(name, steps)
            self.assertNotIn("docs_only", steps[name], name)

    def test_the_scope_job_fails_safe(self) -> None:
        scope_job = self.ci[self.ci.index("\n  scope:\n"):self.ci.index("\n  build-test:\n")]
        self.assertIn('[ "$EVENT" = pull_request ]', scope_job)  # a push to main, a tag and a release call always run everything
        self.assertIn("previous_filename", scope_job)  # a file moved out of the code is not documentation
        self.assertIn("?ref=$BASE", scope_job)  # the decision comes from the base branch, which the pull request cannot change
        self.assertNotIn("actions/checkout", scope_job)  # and nothing of the pull request is run
        self.assertRegex(scope_job, r'DOCS_ONLY=false\n')  # false until the decision says otherwise
        self.assertEqual(scope_job.count("GITHUB_OUTPUT"), 1)

    def test_a_workflow_called_for_a_release_is_never_sorted(self) -> None:
        # linux-release.yml calls this workflow on a tag: github.event_name is then `push`, not `pull_request`.
        self.assertIn("uses: ./.github/workflows/ci.yml", (ROOT / ".github" / "workflows" / "linux-release.yml").read_text())
        self.assertIn('[ "$EVENT" = pull_request ]', self.ci)


class OtherWorkflows(unittest.TestCase):
    """Windows and Linux packages are not required checks: they skip only notes that nothing packages."""
    FILES = ("windows-core.yml", "linux-packages.yml")

    def ignored(self, name: str) -> list[list[str]]:
        text = (ROOT / ".github" / "workflows" / name).read_text()
        return [re.findall(r'"([^"]+)"', line) for line in re.findall(r"paths-ignore: \[(.*)\]", text)]

    def test_the_website_is_still_ignored_and_the_lists_are_the_same_for_a_pull_request_and_a_push(self) -> None:
        for name in self.FILES:
            lists = self.ignored(name)
            self.assertEqual(len(lists), 2, name)
            self.assertEqual(lists[0], lists[1], name)
            self.assertIn("site/**", lists[0], name)

    def test_only_named_notes_are_ignored_never_a_wildcard_that_could_hide_a_packaged_file(self) -> None:
        for name in self.FILES:
            for pattern in self.ignored(name)[0]:
                if pattern != "site/**":
                    self.assertNotIn("*", pattern, f"{name}: {pattern}")
                    self.assertTrue(pattern.endswith(".md"), f"{name}: {pattern}")

    def test_no_document_copied_into_the_windows_package_is_ignored(self) -> None:
        text = (ROOT / ".github" / "workflows" / "windows-core.yml").read_text()
        copied = set(re.findall(r"Copy-Item (docs/[A-Za-z0-9_./-]+\.md)", text))
        self.assertTrue(copied)
        for pattern in self.ignored("windows-core.yml")[0]:
            self.assertNotIn(pattern, copied)


if __name__ == "__main__":
    unittest.main()
