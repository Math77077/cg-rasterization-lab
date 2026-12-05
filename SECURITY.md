# Security Policy

## Scope
**raster-lab** is an educational desktop application that runs locally, with no network access and no user accounts. Still, bugs such as out-of-bounds memory access, stack exhaustion or unsafe handling of exported files can exist in any C++ program, and we take reports about them seriously.

## Supported versions

| Version | Supported |
|---|---|
| Latest release on `main` | Yes |
| `dev` (unreleased) | Best effort |
| Older releases | No |

## Reporting a vulnerability

**Please do not report security issues through public GitHub issues, discussions or pull requests.**

Instead, use GitHub's private reporting:

1. Go to the **Security** tab of this repository.
2. Click **Report a vulnerability**.
3. Describe the issue, including:
   - the affected file or module and version/commit,
   - steps to reproduce (inputs, key presses, clicks),
   - the impact you observed (crash, memory corruption, etc.),
   - a suggested fix, if you have one.

If private reporting is not available, contact the maintainer through the profile listed on the repository page and ask for a private channel before sharing any details.

## What to expect
This is a small, volunteer-maintained project, so responses are best effort:

- We aim to acknowledge reports within **7 days**.
- We will keep you informed while we investigate and prepare a fix.
- Once a fix is released, we will credit you in the release notes if you wish.

## Dependencies
The project downloads **raylib 5.0** at build time through CMake `FetchContent`. Vulnerabilities in raylib itself should be reported to the [raylib project](https://github.com/raysan5/raylib/security); we will update the pinned version when a fixed release is available.