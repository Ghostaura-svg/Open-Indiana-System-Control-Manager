# Guest acceptance record

Use this checklist in the actual OpenIndiana VM. Save a copy of the completed record with the local guest-verification.* log. The report from a different OS is development evidence only.

| Record | Enter the observed value |
|---|---|
| Date, release and kernel | |
| Compiler, CMake, Qt and architecture | |
| VM CPUs and memory | |
| Account role and zone, without credentials | |
| Build, install and first launch | |
| Tests passed, failed and skipped | |
| Limitations and retest date | |

## Automated checks

In a new extraction, as a normal user, run `sh scripts/verify-guest.sh`. Inspect any failure before proceeding. The script installs after successful CTest completion, including permitted skips. The installed smoke check runs after installation. No automated test changes an SMF service or IPS package. The native process test forks and terminates only its own test child.

| Check | Evidence expected on OpenIndiana |
|---|---|
| smoke | All 15 pages render. Two samples supply a CPU delta, physical memory, root usage, hostname, release, uptime, swap and visible tasks. |
| algorithms | Default results, known comparison values, unsafe and safe requests, invalid input and real IPC operations through the single oicc executable. |
| Integrated exercise | Expands all four monitoring pages, runs 27 methods, checks the round-robin result and sends a simulation to Reports before exercising the eight live report categories. |
| native_process_control | Blocks self and stale identity, then signals and reaps a child. |
| services, storage, network, accounts, packages | Input validation and read-only inventories. The guest must have working tools, local SMF and IPS access. Network and publisher delays can cause failures. |
| inspect_file, inspect_groups | Actual helper output includes file ownership and group membership headings. |
| trace | Each fixed program is submitted to dtrace -e for compilation. A missing binary or denied permission can skip this test. Compilation alone cannot verify live tracing. |
| logs | Temporary regular file, missing path, directory, symbolic link, keyword filtering and read limit. |
| security | Checks the status of real svcs and netstat reads. Authentication log access requires separate manual inspection. |
| alerts | Isolated threshold boundary and transition logic. Controlled inputs stay in tests. |
| reports | Owner-only permissions, invalid destination, CSV quoting and formula handling, PDF header and trailer, and category construction. |
| exercise | Three navigation rounds at two window sizes, low alert thresholds in temporary preferences, notification controls, read-only inventories, eight generated report previews and shutdown. |

Repeat after a correction with `(cd build-oi && ctest --output-on-failure)`. Use `ctest -R '^trace$' -V` inside build-oi to inspect a skipped trace. A skip means the feature needs a separate test with suitable rights.

## Live checks
n- [ ] On CPU, Memory, Processes and Storage, expand the inline controls and check that live summaries keep updating. Play and pause a simulation. Compare two methods on the same workload. Save a model report and confirm that it identifies its source. Test the three live demonstrations under your regular account.


Mark each item pass, fail or restricted. Record the observed result. Do not count restricted checks as verified functionality.

- [ ] Run the installed binary on the desktop. Compare Overview with uname -a, cat /etc/release, df -k / and uptime. Compare trends with mpstat 2 3, vmstat 2 3 and prstat. Explain differences in windows and zones.
- [ ] Search and sort processes. Use a disposable sleep child as described in README.md. Cancel first, then confirm SIGTERM only for that PID. Check its removal and actions.log. Confirm PID 1 is blocked.
- [ ] Complete the five management checks in PHASE2.md. Use an isolated, authorized test image for administrative changes. Check cancel paths and re-read after accepted changes.
- [ ] Start each DTrace profile with authorized privileges. For process and file-open counts run `/usr/bin/cat /etc/release` several times in the same guest. Check output, Stop, restart and automatic completion. With restricted rights confirm a clear error without elevation. No activity can mean an empty window.
- [ ] Compare a readable log with `tail /var/adm/messages` or the selected SMF log. Test search, filters, a missing or restricted source and a selected-text export. Confirm the export contains only the selected portion and metadata.
- [ ] Compare Security with `svcs -aH -o state,fmri` and `netstat -an -P tcp`. Confirm an unreadable authentication source is reported. Verify keyword matches against the source text. Do not generate failed logins for this test.
- [ ] Lower one threshold beneath the current reading. Check the banner, history and suppression of duplicates over three readings. Raise it above usage and confirm clearing. Restore the original value. Toggle notifications and restart to check preference persistence.
- [ ] Generate all eight categories. Change views while a report is running. Save TXT, CSV and PDF into a private directory. Open each file and compare with the preview. Try an unwritable destination and verify a clear error.
- [ ] Run for 15 minutes at a one-second interval while switching pages, resizing and refreshing. Observe responsiveness, chart bounds, process memory and any unexpected child processes with prstat. Close during a trace and confirm no trace remains. Restore the preferred interval.

## Failure handling

If a command is absent, capture its name and guest package version. If the offscreen platform is missing, use the XCB instructions in README.md. If CMake fails, record its first compiler diagnostic. A missing package, stale catalog, restricted zone or rights denial should be documented individually. Never supply passwords or publish unreviewed logs. Native acceptance requires evidence from this guest.

## Interface references

Check the guest's installed man pages for its exact release. The [illumos netstat manual](https://smartos.org/man/8/netstat) describes the passive TCP inventory used by Security. The [OpenIndiana administration handbook](https://docs.openindiana.org/pdf/handbook/systems-administration.pdf#page=26) covers service log locations. For DTrace, compare the guest's man dtrace and [illumos DTrace guide](https://illumos.org/books/dtrace/) with src/advanced/trace.cpp. PHASE2.md links the management manuals.
