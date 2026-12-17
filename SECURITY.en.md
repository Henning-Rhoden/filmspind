# Security Policy

## Supported versions

Security updates are provided for the current major version:

| Version | Supported |
| :--- | :---: |
| 0.7.x | ✅ |
| Older | ❌ |

## Reporting a vulnerability

Please report security issues **confidentially** through GitHub Security Advisories:

https://github.com/rhodenhenning-commits/filmspind/security/advisories/new

Do **not** open a public issue for security vulnerabilities. If GitHub Security Advisories is not available, contact the developer through the GitHub profile.

Useful information:

- Filmspind version and distribution
- Affected feature (e.g. import, download, yt-dlp update, export)
- Steps to reproduce and possible impact
- If applicable, a minimal proof of concept or a pointer to the affected code

Do not include real credentials, private video files, or personal data; synthetic data is enough for examples.

## Scope

These areas are particularly relevant:

- Bypassing URL and host validation for downloads or `yt-dlp` updates
- Injecting arguments or paths into `QProcess` calls
- Weaknesses in TLS validation, the redirect allowlist, or SHA-256 verification of updates
- CSV formula injection or broken escaping in exports
- Unintended network access, telemetry, or disclosure of local data
- Execution of content from metadata, thumbnails, or QML text

The following are not security issues under this policy:

- Bugs that occur only with manipulated local files and without a security boundary
- Crashes with no security impact (please report these as a normal issue)
- Problems in external tools such as `yt-dlp`, `ffmpeg`/`ffprobe`, or a JavaScript runtime (please report them there)

## Process

We aim to confirm reports within 72 hours and keep you updated during the investigation. After the fix, the vulnerability is mentioned in the changelog — by agreement.
