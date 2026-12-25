# OpenIndiana System Control Center · user guide

Launch with `sh run.sh` from the extracted OICC folder as an ordinary desktop user. Use the sidebar to change views. Scroll the sidebar on small displays. The top timestamp is the latest dashboard sample. Refresh requests a new sample and refreshes the current management inventory. Use the separate controls on DTrace, Logs, Security and Reports for those sources.

## Integrated simulation controls

On CPU, Memory, Storage or Processes, expand the control next to the live summary. See [the input reference](MODELS.md) and [the classroom walkthrough](WALKTHROUGH.md). Changing a simulation workload never changes live readings. Results stay on their original page while you navigate. Use Report to preview and export the entire calculation in Reports.

## Everyday monitoring

| Page | How to use it |
|---|---|
| Overview | Read the guest release, host, architecture, kernel, uptime, user, resource utilization and visible process count. Root usage is for the mounted root filesystem. |
| CPU | Wait for two samples. Compare aggregate busy time, online logical CPU readings, model and load averages. History shows the last 90 samples in order. Missing values produce gaps. |
| Memory | Compare physical total, available pages and used RAM. Virtual swap reservations have separate accounting and can include memory. |
| Processes | Search names, filter by user, click CPU or RSS headers to sort and double-click a row for its parent chain. Select a signal and confirm the exact PID. SIGTERM may cause data loss. Never test on an important application. |
| Settings | Select a theme, a one-to-sixty second sample interval, initial page and warning visibility. The About section identifies the build and framework. Preferences are saved per user. |

## Administration

Each management view has its own operation selector, target or search controls and read-only result area. Raw output preserves the columns and units emitted by the guest. An empty inventory, a command error and an unavailable interface have different meanings. Check the status line before drawing conclusions.

- **Services** lists SMF instances. Choose an instance and inspect its enabled state, dependencies and dependents. Temporary operations and persistent configuration have separate choices.
- **Storage** shows filesystem allocation, disks, pool health, datasets, snapshots and selected properties. All operations are read-only.
- **Network** shows link traffic, addresses, MACs where visible, packet errors, routes and connections. Keep Link traffic visible for two samples. The three-second graph totals visible links and can count stacked interfaces more than once.
- **Users & permissions** shows account IDs, primary and supplementary memberships, home directories, shells, owner and mode. Supply an absolute guest path for file inspection. The lstat view reports the symbolic link itself. ACL visibility depends on the filesystem.
- **IPS packages** lists installed and remote packages, publisher information and details. For a change, check the exact package stem and open the dry run details. Review dependencies before confirming.

Only confirm changes you are authorized to perform. The OS enforces rights. The program never asks for a password. An accepted request should be checked again against current state. Keep the VM running until the command finishes. See PHASE2.md for command arguments and troubleshooting.

## DTrace

Choose a profile and press Start. Press Stop at any time. The application invokes /usr/sbin/dtrace directly under the current account. It accepts no custom D code. Missing permissions or probes can prevent a run. The raw DTrace error is displayed. Do not run the desktop application as root to bypass a restriction.

| Profile | Aggregation |
|---|---|
| Process execution | Successful exec events grouped by executable name |
| System calls | Syscall entry counts grouped by syscall name |
| File opens | Entries to open-family calls by executable, including failed attempts |
| CPU sampling | 97 Hz profile samples of non-idle activity grouped by executable |

A two-second window displays up to 12 leading counts and resets the aggregation. Each run ends after approximately 31 seconds with a separate timeout. Counts depend on activity, provider support, privileges and zone visibility. They are neither elapsed times nor percentages. The profiles collect no file contents, arguments or passwords. Tracing adds overhead. Stop when finished.

## Logs & events

Choose a listed source and press Load. Sources include /var/adm/messages, /var/log/syslog, /var/adm/loginlog, regular SMF log files discovered under /var/svc/log and the local actions.log. A source may be missing, restricted or empty. The local log is created when an action is recorded. Only the final 256 KiB are read. The viewer rejects symbolic links and nonregular files.

Use the case-insensitive line search for a date, service or event. Warning and error filters match keywords, so they can miss events or include unrelated text. Select the required text in the results and choose Export selection. The TXT file includes source and export time. Review identifiers and private messages before sharing.

## Security and alerts

The Security page runs a read-only check at launch, every 30 seconds and on explicit request. It lists SMF maintenance or degraded instances, local TCP listeners, up to 20 recent authentication keyword matches and processes reaching the configured CPU limit. A listener does not establish outside reachability. Authentication messages and CPU spikes are reasons to investigate, not proof of compromise. No active network probing, malware detection or remediation is performed.

Alerts compares CPU, physical RAM used, root filesystem usage and individual process CPU against inclusive percentage limits. A higher root usage limit corresponds to less free space. The SMF alert follows the service check. The page shows active categories and the last 200 category transitions for this session. A steady high reading does not generate repeated events. Missing data removes an active reading without asserting recovery. The notification preference hides the banner and sampling warnings while retaining the Alerts page. Notifications stay inside the app.

## Reports

Select System overview, CPU and memory, Processes, Storage, Network, Services, Security or Alert history. Generate freezes a snapshot for review. The preview shows available sample and check times. Storage and network inventory commands run when requested. Re-generate for newer values. Exports are saved locally using an atomic write with owner read/write permissions.

Choose PDF for a printable document, TXT for plain text, or CSV for quoted rows. CSV includes metadata rows, then category-specific data. Potential spreadsheet formulas receive a leading apostrophe. Supply the correct filename extension. Protect reports containing process names, network endpoints, account information or log excerpts.

## Recovery

For an unavailable field, check the exact source in scripts/probe.sh. For a command failure, read the exit status and message. An administrator may need to verify existing rights. A timeout or truncated preview blocks an administrative change. For stale data, re-run the relevant read. If Qt cannot load a platform plugin, use the guest graphical terminal and check the matching Qt plugin installation. Record the guest release, application version, command and error before reporting a problem.

## Reading the integrated controls

A live value at the top always comes from the current OS sample. Simulate shows an editable classroom calculation. Report captures the full calculation, even if playback is paused. Process IDs inside a scheduling diagram identify jobs in the example. They cannot be selected for signals. The separate live process table below still requires explicit confirmation for signals. Live demo options are labeled and must be started by hand.

| Same page | What to compare |
|---|---|
| CPU | Live load and usage remain visible while comparing average wait in simulated ticks |
| Memory | Monitor physical use while comparing page faults or remaining space in modeled holes |
| Processes | View actual process counts while tracing wait graphs or verifying a new isolated child |
| Storage | Compare an observed filesystem with the behavior of a modeled moving disk head |

Snapshots in the ZIP show the integrated interface during Linux Mint tests. OpenIndiana-only fields were unavailable there. They contain no stored readings used by the program.
