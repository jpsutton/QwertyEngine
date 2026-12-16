#!/usr/bin/env bash
# CI: does the pull request change anything besides docs? Writes source=true or
# source=false to $GITHUB_OUTPUT. Docs are Markdown files and docs/ (the README
# screenshots). A manual run, or a pull request too big to list, counts as source.
# Needs GH_TOKEN, PR (the pull request number, empty for a manual run) and CHANGED
# (its changed_files count).
set -euo pipefail
source=false
if [[ -z ${PR:-} ]] || (( ${CHANGED:-0} >= 3000 )); then
  source=true
else
  # Renames list both names, so moving a source file into docs/ counts.
  while IFS= read -r f; do
    case $f in
      docs/*|*.md) ;;
      *) source=true ;;
    esac
  done < <(gh api --paginate "repos/$GITHUB_REPOSITORY/pulls/$PR/files" \
             -q '.[] | .filename, (.previous_filename // empty)')
fi
echo "source=$source" >> "$GITHUB_OUTPUT"
if [[ $source == false ]]; then
  echo "Docs only: nothing to build" >> "$GITHUB_STEP_SUMMARY"
fi
