# MyLitleOPT compatibility contract (139 and later)

This is a release requirement for every future optimization, including aggressive
AI changes. Native optimization code, script content and saved-state obligations
form a dependency graph. A segment is not independent just because it has a DLL.

1. Declare all native entry points, called helpers, data/layout assumptions, DLL
   consumers, script files and persistent-state dependencies. Add a reviewed
   contract before adding a segment to edition.json. Unknown dependencies fail
   closed. Do not retain old numeric RVAs during a port without checking calls.
2. Preflight every segment before starting the game. Validate complete native
   function footprints, shared image/layout, adapter source, DLL integrity and
   lifetime roots. The closed-world catalog contains hashes, never game code.
   A changed shared structure disables all dependent segments, not only the first
   hook whose prologue happens to differ. Never guess relocated addresses from a
   short signature or accept an arbitrary new EXE by changing its expected hash.
3. Keep data coupled to its native handlers. If conversion/recovery support for
   aggregated population is unavailable, do not silently open converted saves.
   Recovery needs a compatible game/mod pair. Never inspect, rewrite or claim to
   repair saves as part of automatic compatibility detection.
4. Installation is transactional only before simulation starts. If an adapter
   fails after any write, discard the still-gated owned child, remove the segment
   and dependents, and create a fresh child. Never resume a half-patched process,
   unload live callbacks, swallow an access violation or automatically restart
   an already running/crashed campaign. Limit startup attempts.
5. Cache/worker changes must retain guarded native fallbacks, owner/world/load
   epochs, complete buffer publication and lifetime roots. Compatibility checking
   is launch-only, not an added daily/frame poll. Runtime caches are not proof of
   ABI compatibility.
6. Publish an explicit local report of admitted/disabled segments and reasons.
   Re-evaluate each launch; do not make a temporary quarantine permanent across
   package or game updates. As of 178.2, report unavailable components in diagnostics
   and in the settings controls. Show (+MLOPT*) only for verified High process
   priority and a main thread at +2 at startup. Otherwise show (+MLOPT).
7. Release checks must include local and shared code changes, missing/corrupt
   files, dependency closure, incomplete script patches, failure after a partial
   write, clean retry, normal exit, installer/Repair/uninstall and persistent-save
   protection. Current-build startup/game evidence and synthetic future-build
   tests are separate claims. A synthetic mutation is never executed as a game.
8. No changes to network policy, antivirus, firewall, anti-cheat, OS security or
   other mods to bypass compatibility. Only our temporary projection and owned
   startup processes may be modified. Preserve user launcher chains and backups.

Practical limit: 139 only permits unknown binaries with the same PE layout and
unchanged shared bytes, except explicitly attributed whole functions. Static
call/address dependencies are conservative; vtable/data function targets are
shared. Larger rebuilds normally disable native code. This is selective refusal,
not an automatic port to arbitrary future versions. It cannot guarantee that a
future semantic change with an unchanged ABI will be harmless. Expand admission
only with new evidence and client tests, never by weakening guards to pass tests.

The release sealer rejects stale contracts and undeclared native segments. The
private builder and failure-injection suite are in work/resilience139 in the
development project. A catalog must be regenerated after an intentional code or
content edit, reviewed, and tested before sealing a release.
