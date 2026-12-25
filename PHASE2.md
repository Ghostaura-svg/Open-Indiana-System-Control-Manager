# Management reference for OpenIndiana System Control Center 1.0.0

This guide covers the five management pages preserved in the integrated build. See README.md for the recommended guest verification workflow.

## Install inside VirtualBox

Copy OICC-Integrated.zip into the guest using your usual transfer method. Extract it to a writable directory in your guest home folder. Open a terminal in the extracted directory containing CMakeLists.txt. Run as your regular desktop account.

```sh
sh scripts/probe.sh
sh scripts/build-openindiana.sh
"$HOME/.local/bin/oicc"
```

The second command checks the OS and compiler tools, configures a 64-bit Release build in build-oi, builds with two jobs, runs CTest, then installs the executable only if the tests pass. A prior installation at that same path will be replaced. To keep an older installation use the manual procedure in README.md with a different install prefix. The GUI needs a working desktop display. The tests use the Qt offscreen plugin.

Dependencies include g++ with C++17, GNU make, CMake and CTest 3.16+, Qt 6 or Qt 5.12+ with Widgets, Concurrent, development and platform plugins, illumos headers, libkstat, and the commands below. For a nonstandard Qt prefix set CMAKE_PREFIX_PATH before configuration.

After a failure, review the first error. A missing Qt plugin, an unavailable publisher, insufficient delegated rights, a restricted zone or a missing command can affect native results. Once resolved, rerun the script. To repeat one test from this directory run, for example,

```sh
(cd build-oi && ctest -R '^services$' --output-on-failure)
```

## Page controls

Choose an operation in the dropdown. Inventory views load automatically. Use the line filter to search results. For services or packages, click a list line and verify the target field or type the exact identifier. Select an action and press Read or Review. Refresh reloads inventories only. Targeted requests always require an explicit click. Reads are asynchronous, with a 30 second timeout or 180 seconds for IPS. Output is capped at 8 MiB and truncated previews cannot authorize a change. The source for each operation is in src/management. The Qt controller and graph are in src/ui/management.cpp.

## Tests inside the guest

| CTest name | Interface and expected results | Manual checks |
|---|---|---|
| services | svcs -aH -o fmri,state,stime lists instances. svcs -l shows enabled state and details. -d and -D show dependencies and dependents. | Filter on an instance. Check both directions and cancel a review. On an authorized disposable application service, verify temporary start/stop, restart and persistent enable/disable with svcs -l. Restore the original state. |
| storage | df -k, iostat -En, zpool list/status and zfs list/get display mounted usage, devices, capacity, pool health, datasets, snapshots and properties. | Compare with the same commands in a terminal. An empty snapshot inventory is valid. The initial storage manager is read-only. |
| network | kstat -p -m link, ifconfig -a, dladm show-phys/show-link and netstat -in/-an/-rn show link counters, IP/MAC, status, errors, connections and routes. | Leave Link traffic visible for at least two three-second samples. Compare receive/transmit changes during an ordinary transfer. The graph sums link byte deltas over elapsed time. Stacked links may count traffic twice. A counter reset or link change starts a new baseline. No network settings are changed. |
| accounts | getpwent, getgrent, lstat and ls -ldV show names, UID/GID, home, shell, group members, mode, owners and ACLs. | Inspect / and a file you own. Compare with ls -ldV. Check a missing path. Lookup results depend on name services and access. Password fields are never displayed. Inspection is read-only. |
| packages | pkg list -H, pkg list -aH, pkg publisher and pkg info with optional -r show installed and repository packages, publishers and versions. | Filter Available packages by name. Review an exact stem. Cancel and verify pkg history. Only on an authorized test image, test install, update when a newer version exists, and uninstall on a disposable package. Recheck pkg list and history. |

Automated module tests verify command definitions and validation. On SunOS they also check executable availability and run inventory commands, including IPS catalog access. They never invoke service or package writes. The inherited native_process_control test signals its own disposable child. The smoke test renders all 15 pages and checks the Phase 1 collectors. The inspect_file and inspect_groups tests exercise the actual helper process. Automated checks do not establish that a confirmed transaction succeeded or that every graphical interaction works. Complete the manual checks before accepting Phase 2.

## Administrative controls

Service operations use svcadm enable -t, disable -t, restart, enable or disable. The tool only accepts a full service instance FMRI and protects system, milestone, network, platform and device namespaces. Other services can also be critical. Review dependencies before proceeding. An accepted SMF request may finish asynchronously.

IPS uses a single anchored pkg:/ stem. Install, update and uninstall first request a verbose dry run with -n -v. Open the confirmation details and read the full plan. The package repository or system state can change between planning and execution. IPS may change dependencies or require rebooting.

Only a confirmed action invokes /usr/bin/pfexec with a fixed program and arguments. OpenIndiana enforces the current user's assigned rights and SMF authorizations. Run the desktop application unprivileged. If authorization fails, consult the guest administrator. The application never collects passwords, grants privileges or retries with sudo. The action and result are recorded in actions.log under Qt AppLocalDataLocation. This is a user-writable log. The application blocks a change if it cannot record the request. Keep the guest running until the operation finishes.

## References

The command definitions follow the [illumos service listing](https://smartos.org/man/1/svcs), [SMF control](https://smartos.org/man/8/svcadm), [ZFS](https://smartos.org/man/8/zfs) and [kernel statistics](https://smartos.org/man/8/kstat) manuals and the [OpenIndiana IPS handbook](https://docs.openindiana.org/handbook/getting-started/). The installed guest manual pages and test results determine compatibility.
