# Security maintenance 1.0.1

Baseline: v1.0.0, commit 7b76025e9be4e5076040b4a6ed07ac2218cf1321.
Tested maintenance candidate: 1.0.1-0.1. Final build candidate: 1.0.1-1, package digest and ELF checks passed; installed and running by maintainer report. Release approved by maintainer on 2026-12-15. Final installed-file verification and local backup cleanup have not been independently confirmed.

## Scope and status

| ID | Baseline | Candidate | Validation remaining |
|---|---|---|---|
| NET-01 | Owner-only plaintext credentials.json | Owner-only standalone device-lock Secrets; journal stores identifiers, not credentials; read-back before activation; recover pending/retired/clearing operations; no plaintext fallback; retain unsaved rotated response in memory and stop network until storage is retried | Failure/retry and removal with disposable credentials; direct refresh-token identity comparison not performed |
| NET-02 | HTTPS constants, no explicit redirect policy or TLS floor | Reject all 3xx, require TLS >=1.2 and peer verification, no cookie/cache handling | Native probe passed; live TLS and redirect fixtures remain |
| NET-03 | Unbounded readAll on replies and local JSON | 64 KiB OAuth, 2 MiB measurement/local JSON; bounded buffer and parser, abort oversized declared/streamed bodies; retain 20-second deadline | Native probe passed; live oversized-response integration remains |
| NET-04 | System Qt/Silica/SailfishApp | Full baseline Git tree reviewed: no vendored third-party libraries; new system Sailfish Secrets dependency declared | Installed dependency inventory completed; vendor backports/CVE coverage remains unverified |

Sailjail retains existing organization/application identity and adds only Secrets to Internet. Qt 5.6-compatible redirect attribute is intentional. Build flags request PIC objects linked as PIE, RELRO/NOW and strong stack protector. Verify actual ELF and RPM, not just flags.

Source comparison: 12/12 new maintenance wiring conditions met (baseline 0/12 for these newly introduced conditions). This is a static check, not a compiled or runtime test.

## Tests

- Standalone console test project: tests/security_probe.pro. Build with the matching Sailfish Qt Core/Network and Sailfish Secrets development libraries; no QtTest module is required. Run the resulting security_probe binary in the target environment. It uses the actual production helpers for TLS policy, declared and streamed reply limits, credential validation, UUID validation and local JSON bounds. Native probe executed on Jolla Phone 2026 (aarch64): 6/6 PASS.
- Use an existing configured installation for migration: verify startup, last readings, interval, HS/GST and cover, and confirm legacy file is gone without printing its contents. Confirm state file contains identifiers/flags only, permissions are 0600, directory 0700.
- Restart app, reboot phone, verify DeviceLock interaction and continued access.
- Verify manual/automatic refresh, source labels/timestamps, 429 no extra fallback, offline cache and reconnect. Verify demo before credentials and hidden after setup. Verify saving only the interval does not change credentials.
- Force token renewal only after migration is confirmed; verify new active identifier survives restart. Use a disposable account for fault injection and removal; never intentionally discard a production refresh token.
- Test denied/cancelled Secrets access. No network request or plaintext fallback while vault is not ready. Retry secure storage; if a rotation was returned but not stored, keep the app open.
- Test account change and removal with a disposable account: cache and secrets must not survive successful removal; settings interval may remain.
- Verify clean build, RPM integrity, dynamic version, dependencies, license, hardening, no credentials in payload or logs. Compare production baseline before publishing.

## Device validation — 2026-12-15

Candidate RPM SHA256: 9e591994a3471ac810e1d6006fedb11d6fe94bc7f9ce8c83ffe5e669382ab983.
Clean build after explicit sailfishapp linkage; RPM hash and installed files verified. PIE, non-executable stack, GNU_RELRO, NOW and stack protector confirmed by readelf. FORTIFY not yet confirmed. Sailjail Internet;Secrets and identity verified.
Migration from 1.0.0-1 passed without new credentials; legacy JSON absent; journal contains only active and schema, 0600 within 0700 directory. App restart, readings, interval change, offline preservation, reconnect and phone reboot passed by maintainer report.
Original access expiration 2026-12-09 11:50 local, before successful migration on December 15; successful authenticated readings after migration and reboot demonstrate renewal and persistence of a usable credential set. No separate token identity comparison was performed.
All ldd dependencies resolved; system libssl/libcrypto 1.1 linked transitively; system OpenSSL 3.5.7 also installed. Public upstream 1.1.1 support ended 2023-09-11. Exact Jolla backport coverage and applicability require package-level review; do not replace system ABI libraries from this app.
Initial native probe build blocked by missing SDK QtTest module; converted to console checks using the same production helpers. i486 SDK runtime lacked libsailfishsecrets.so.0; aarch64 probe compiled and ran on the phone: requestPolicy, declaredSize, streamedSize, credentialValidation, journalIdentifier, localFileLimit all PASS (6/6). These are helper-level checks with synthetic replies; no real invalid-certificate or redirect server fixture was executed.

Dependency inventory on device: Qt Core/Network 5.6.3+git60-1.19.6.jolla; libsailfishsecrets 0.2.44-1.14.3.jolla; openssl1.1 1.1.1w+git1-1.1.3.jolla. The installed openssl1.1 changelog records packaging/compatibility changes, not post-EOL security backports. System CVE coverage is not established; no bundled libraries were found. Track this separately from application-specific fixes.

Final RPM 1.0.1-1 SHA256: 527af6b6879cb90b4724692bf97c7f3d53f2eaaa55b607bbcec97749ea815490. Build flags verified: -O2, -Wp,-D_FORTIFY_SOURCE=2, -fstack-protector-strong in CFLAGS/CXXFLAGS with no later weaker flag, -Wformat-security. Final package digest check (rpm -K --nosignature) passed; final ELF confirms PIE, NX stack, GNU_RELRO, BIND_NOW/NOW and stack protector symbol. Maintainer reports final package installed and running. Final installed-file verification and temporary plaintext backup cleanup pending.

Outstanding extended verification: live invalid-TLS/redirect fixtures and destructive Secrets failure/removal scenarios with disposable credentials; exact system CVE coverage remains unverified. Do not risk the working production account for these tests.

## Recovery limits / rollback

A remote OAuth refresh and a local disk write cannot be one atomic transaction. A process/device failure between Netatmo rotating a token and durable Secrets storage may require generating a fresh refresh token. The journal recovers a pending secret once it exists; in-process retry keeps an unsaved response only while the app remains open.

The old 1.0.0 RPM cannot read the new Secrets format. Retain the verified original RPM, but do not assume an old plaintext backup has a usable refresh token after rotation. Do not copy tokens to logs or source control. For rollback after migration, use a freshly generated refresh token if required; do not delete the vault or reset it merely to test downgrade. Release only after explicit approval and completed practical tests.
