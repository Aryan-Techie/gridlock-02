#!/bin/bash
# runs.sh [sha]: what GitHub's machines say about a commit ("play" is the suite, two "build", "start" is the app in Android, "cost" what the shaders cost on phones).
# runs.sh sha notes: also what they noted, shortened.  runs.sh sha all [job]: every note of all jobs, or of this one, in full and with its line ends: tables, for instance
S=$(git rev-parse "${1:-HEAD}"); R=repos/$(git remote get-url origin | sed 's/\.git$//; s#.*[:/]\([^/]*/[^/]*\)$#\1#' | tr 'A-Z' 'a-z')
jobs() { gh api "$R/commits/$S/check-runs?per_page=50" --jq ".check_runs[] | $1" 2>&1; }
jobs '[.id,.name,.status,.conclusion,.started_at,.completed_at] | @tsv' | head
if [ "$2" = all ]; then
  for id in $(jobs "select(\"${3}\" == \"\" or .name == \"${3}\") | .id"); do gh api "$R/check-runs/$id/annotations?per_page=100" --jq '.[] | select(.title | test("^picture") | not) | "\n--- " + .annotation_level + ": " + .title + "\n" + .message' 2>&1 | grep -v 'Node.js 20'; done
elif [ -n "$2" ]; then
  for id in $(jobs .id); do gh api "$R/check-runs/$id/annotations?per_page=60" --jq '.[] | [.annotation_level,.message] | @tsv' 2>&1 | grep -v '/9j/\|Node.js 20' | cut -c1-900; done
fi
