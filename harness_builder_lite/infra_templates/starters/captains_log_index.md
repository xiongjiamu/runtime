# Starter Template: Captain's Log Index
#
# Used by harness-init.md Step 7 to initialize remaining content files.
# Replace ALL {placeholder} variables with project-specific values.
#
# When to start: Don't create at init. Create when the log exceeds ~500 lines
# (~15-20 sessions) and searching becomes painful. Premature indexing is overhead
# for a file that fits in one read.
#
# Principles:
# - The index is mechanically generated (grep session headers, extract summaries),
#   not manually maintained.
# - Keep one-line summaries — the full narrative stays in the log.
# - Update the index at milestone close or during `/optimize-harness full`.
# - The index enables retrieval: "What happened in S45?" -> grep index -> read
#   that section of the log.

# Captain's Log — Index

| Session | Date | Milestone | Summary |
|---------|------|-----------|---------|
| S1 | {date} | M0 | Project init, dev harness setup |
