#!/usr/bin/env python3
"""Opens an issue for each scheduled workflow whose last run on master is red, and closes it when green again.

Run daily by .github/workflows/scheduled-health.yml, after the nightlies (docs/tasks/0612): a scheduled workflow
reports to nobody, so the nightly differential check stayed red for 18 nights unseen (0624). For every workflow
with a `schedule:` trigger it reads the latest completed run on the default branch and keeps one open issue per
red workflow, labelled `nightly-red`: a new red run adds a comment, a green run closes it. A workflow with no
scheduled run for STALE_DAYS is red too (GitHub turns schedules off on a quiet repository). The merge steward
reads the open `nightly-red` issues at every wake (docs/steward-checklist.md).

    GH_TOKEN=... python3 scripts/scheduled_health.py --repo OWNER/NAME [--include-dispatch] [--dry-run]
    python3 scripts/scheduled_health.py --self-test

It calls the GitHub REST API through the `gh` CLI, which Actions runners have.
"""
import argparse
import datetime
import json
import subprocess
import sys

LABEL = "nightly-red"
TITLE = "Scheduled run red: {name}"
RED = {"failure", "timed_out", "cancelled", "startup_failure", "action_required"}
STALE_DAYS = 9  # the weekly workflows run every 7 days


def gh_api(path, method="GET", fields=None):
    command = ["gh", "api", "-X", method, path]
    for key, value in (fields or {}).items():
        command += ["-f", f"{key}={value}"]
    listing = method == "GET" and "/issues" in path
    if listing:
        # Issue lists come one page at a time; one item per line across the pages
        command[2:2] = ["--paginate", "--jq", ".[]"]
    out = subprocess.run(command, check=True, capture_output=True, text=True).stdout
    if listing:
        return [json.loads(line) for line in out.splitlines() if line.strip()]
    return json.loads(out) if out.strip() else None


def scheduled_workflows(repo, default_branch):
    """(name, path, id, disabled, created_at) of the workflows whose file on the default branch has a schedule trigger: the active
    ones, and those GitHub turned off for inactivity (disabled true), not those a person turned off"""
    workflows = gh_api(f"repos/{repo}/actions/workflows?per_page=100")["workflows"]
    found = []
    for workflow in workflows:
        if workflow["state"] not in ("active", "disabled_inactivity") or not workflow["path"].startswith(".github/workflows/"):
            continue
        content = subprocess.run(["gh", "api", f"repos/{repo}/contents/{workflow['path']}?ref={default_branch}",
                                  "-H", "Accept: application/vnd.github.raw"], capture_output=True, text=True)
        if content.returncode == 0 and "\n  schedule:" in content.stdout:
            found.append((workflow["name"], workflow["path"], workflow["id"], workflow["state"] == "disabled_inactivity",
                          workflow.get("created_at")))
    return found


def latest_run(repo, workflow_id, branch, events):
    runs = []
    for event in events:
        page = gh_api(f"repos/{repo}/actions/workflows/{workflow_id}/runs?branch={branch}&event={event}&status=completed&per_page=1")
        runs += page["workflow_runs"]
    return max(runs, key=lambda run: run["created_at"], default=None)


def red_jobs(repo, run):
    jobs = gh_api(f"repos/{repo}/actions/runs/{run['id']}/jobs?per_page=100")["jobs"]
    return [job["name"] for job in jobs if job.get("conclusion") in RED]


def decide(name, run, jobs, issue, now, disabled=False, created=None):
    """The action for one workflow: ("open", body), ("comment", body), ("close", body) or None

    `run` is its latest completed scheduled run (None when there is none), `issue` its open nightly-red issue,
    `disabled` whether GitHub turned its schedule off for inactivity, `created` when the workflow was added: a new
    workflow with no run yet is not red before STALE_DAYS have passed."""
    if disabled:
        red, body = True, f"GitHub turned the schedule of `{name}` off for inactivity; enable the workflow again."
    elif run is None and created and (now - parse_time(created)).days <= STALE_DAYS:
        red, body = False, f"`{name}` is new and has not run on schedule yet."
    elif run is None:
        red, body = True, f"`{name}` has no completed scheduled run on the default branch."
    else:
        age = (now - parse_time(run["created_at"])).days
        link = f"[run {run['run_number']}]({run['html_url']}) of {run['created_at'][:10]} ({run['event']}, {run['head_sha'][:7]})"
        if run["conclusion"] in RED:
            red = True
            body = f"`{name}` ended `{run['conclusion']}` in {link}."
            if jobs:
                body += "\n\nRed jobs:\n" + "".join(f"- {job}\n" for job in jobs)
        elif age > STALE_DAYS:
            red, body = True, f"`{name}` has not run on schedule for {age} days; the last was {link}."
        else:
            red, body = False, f"`{name}` is green again: {link}."
    if red:
        if issue is None:
            return "open", body
        # One comment per red run, not one per day
        if run is not None and run_marker(run) in issue.get("seen", ""):
            return None
        return "comment", body
    return ("close", body) if issue is not None else None


def parse_time(text):
    return datetime.datetime.fromisoformat(text.replace("Z", "+00:00"))


def run_marker(run):
    return f"<!-- run {run['id']} -->" if run else ""


def apply(repo, name, action, body, issue, run, dry_run):
    if action is None:
        return
    print(f"{name}: {action}: {body.splitlines()[0]}")
    if dry_run:
        return
    text = body + "\n\n" + run_marker(run)
    if action == "open":
        gh_api(f"repos/{repo}/issues", "POST", {"title": TITLE.format(name=name), "body": text, "labels[]": LABEL})
    elif action == "comment":
        gh_api(f"repos/{repo}/issues/{issue['number']}/comments", "POST", {"body": text})
    else:
        gh_api(f"repos/{repo}/issues/{issue['number']}/comments", "POST", {"body": text})
        gh_api(f"repos/{repo}/issues/{issue['number']}", "PATCH", {"state": "closed", "state_reason": "completed"})


def open_issues(repo):
    """{workflow name: issue}, each with "seen": the run markers of its body and comments"""
    issues = {}
    prefix = TITLE.format(name="")
    for issue in gh_api(f"repos/{repo}/issues?labels={LABEL}&state=open&per_page=100"):
        if "pull_request" in issue or not issue["title"].startswith(prefix):
            continue
        comments = gh_api(f"repos/{repo}/issues/{issue['number']}/comments?per_page=100")
        issue["seen"] = (issue.get("body") or "") + "".join(c.get("body") or "" for c in comments)
        issues[issue["title"][len(prefix):]] = issue
    return issues


def self_test():
    now = datetime.datetime(2026, 11, 29, 8, tzinfo=datetime.timezone.utc)

    def run(conclusion, day=29, number=7, event="schedule"):
        return {"id": 100 + number, "run_number": number, "html_url": "https://example.invalid/run", "event": event,
                "created_at": f"2026-11-{day:02d}T02:17:00Z", "head_sha": "0123456789", "conclusion": conclusion}

    issue = {"number": 5, "seen": ""}
    checks = [
        (decide("fuzz", run("failure"), ["differential"], None, now)[0], "open"),
        ("differential" in decide("fuzz", run("failure"), ["differential"], None, now)[1], True),
        (decide("fuzz", run("cancelled"), [], None, now)[0], "open"),
        (decide("fuzz", run("timed_out"), [], issue, now)[0], "comment"),
        (decide("fuzz", run("failure"), [], {"number": 5, "seen": "<!-- run 107 -->"}, now), None),
        (decide("fuzz", run("success"), [], issue, now)[0], "close"),
        (decide("fuzz", run("success"), [], None, now), None),
        (decide("fuzz", run("skipped"), [], None, now), None),
        (decide("tla", run("success", day=10), [], None, now)[0], "open"),
        (decide("tla", run("success", day=22), [], None, now), None),
        (decide("tla", None, [], None, now)[0], "open"),
        (run_marker(run("failure")), "<!-- run 107 -->"),
        (decide("fuzz", run("success"), [], None, now, disabled=True)[0], "open"),
        (decide("fuzz", run("success"), [], {"number": 5, "seen": "<!-- run 107 -->"}, now, disabled=True), None),
        (decide("new", None, [], None, now, created="2026-11-29T01:00:00Z"), None),
        (decide("new", None, [], issue, now, created="2026-11-29T01:00:00Z")[0], "close"),
        (decide("old", None, [], None, now, created="2026-11-01T01:00:00Z")[0], "open"),
    ]
    failed = [(i, got, want) for i, (got, want) in enumerate(checks) if got != want]
    for i, got, want in failed:
        print(f"self-test check {i}: got {got!r}, want {want!r}", file=sys.stderr)
    print(f"self-test: {len(checks) - len(failed)} of {len(checks)} checks pass")
    return 1 if failed else 0


def main():
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("--repo", help="OWNER/NAME")
    parser.add_argument("--branch", default="master")
    parser.add_argument("--include-dispatch", action="store_true",
                        help="count manual runs on the branch too, to check this workflow with a deliberately red dispatch")
    parser.add_argument("--dry-run", action="store_true", help="print the actions, change no issue")
    parser.add_argument("--self-test", action="store_true", help="check the decisions on fixed runs and exit")
    args = parser.parse_args()
    if args.self_test:
        return self_test()
    if not args.repo:
        parser.error("--repo is required")
    if not args.dry_run:
        # The label may exist already (422)
        subprocess.run(["gh", "api", "-X", "POST", f"repos/{args.repo}/labels", "-f", f"name={LABEL}", "-f", "color=d73a4a",
                        "-f", "description=A scheduled workflow is red on master (scripts/scheduled_health.py)"],
                       capture_output=True, check=False)
    events = ["schedule", "workflow_dispatch"] if args.include_dispatch else ["schedule"]
    issues = open_issues(args.repo)
    now = datetime.datetime.now(datetime.timezone.utc)
    red = 0
    for name, _, workflow_id, disabled, created in scheduled_workflows(args.repo, args.branch):
        run = latest_run(args.repo, workflow_id, args.branch, events)
        jobs = red_jobs(args.repo, run) if run and run["conclusion"] in RED else []
        issue = issues.get(name)
        action, body = decide(name, run, jobs, issue, now, disabled, created) or (None, "")
        red += action in ("open", "comment") or (action is None and issue is not None)
        apply(args.repo, name, action, body, issue, run, args.dry_run)
    print(f"{red} scheduled workflow(s) red")
    return 0


if __name__ == "__main__":
    sys.exit(main())
