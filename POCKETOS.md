# SDL for PocketOS

SDL release-2.28.5 with the changes that [PocketOS](https://github.com/pocket-foundation/pocket-os) 1.0.0 uses, for the TrimUI Brick Pro (made in December 2026).

- **Original project:** https://github.com/libsdl-org/SDL. Please report problems with PocketOS to PocketOS, not there.
- **What is changed:** every commit after `release-2.28.5` in the branch `pocketos-1.0.0`, one change per commit.
- **Licence:** unchanged, zlib.
- PocketOS is not affiliated with the original project.

## Work on it

```bash
git clone -b pocketos-1.0.0 https://github.com/pocket-foundation/SDL.git
```

The options PocketOS builds it with are in [`os/configs/common.config`](https://github.com/pocket-foundation/pocket-os/blob/main/os/configs/common.config). A change goes into PocketOS as a patch file (`git format-patch`) in the folder [`os/patches/sdl2`](https://github.com/pocket-foundation/pocket-os/tree/main/os/patches/sdl2).
