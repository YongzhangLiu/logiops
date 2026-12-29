# ToggleSmartHires

`ToggleSmartHires` is a button action that switches a Logitech mouse between
two complete scroll-wheel modes with one press:

- **Smooth**: free-spinning wheel, hi-res scrolling enabled, wheel events
  routed through logiops (`target` enabled) to the configured `hiresscroll`
  gestures.
- **Ratchet**: SmartShift engaged (ratcheted wheel), hi-res disabled, and
  `target` disabled so the OS receives native low-resolution wheel events.

## Why this exists

SmartShift only controls how the wheel moves mechanically. Hi-res scrolling
and event targeting are separate settings, and they must change together for a
usable single-button toggle:

- With `target: true` in ratchet mode, the wheel produces far fewer physical
  events, but logiops still processes them through the hi-res axis gestures
  and applies their multiplier. The result is very slow scrolling.
- With `target: false` in smooth mode, hi-res scrolling and the configured
  hi-res axis multipliers are never applied.
- Without hi-res on the device, smooth mode produces only coarse wheel events.

`ToggleSmartHires` reads the current SmartShift state from the device and
flips all three settings together. The enabled/disabled state of SmartShift
is the source of truth; the action keeps `hires` and `target` aligned with it.

## Implementation notes

- **Action**: `src/logid/actions/ToggleSmartHires.{h,cpp}`; registered in
  `Action.cpp`, `config/schema.h`, and `src/logid/CMakeLists.txt`. It requires
  both the SmartShift and HiresScroll features.
- **State synchronisation**: changing the wheel mode through the backend
  (`setMode`) only updated the device, leaving `HiresScroll`'s cached `_mode`
  and `_mask` stale. A later `configure()` or profile update would write the
  stale value back and revert the wheel. `HiresScroll` now exposes
  `setHires()`, `setInvert()`, and `setTarget()` which update both the cached
  configuration and the device; the IPC setters and `ToggleHiresScroll` use
  them too. `SmartShift::setActive()` does the same for the SmartShift active
  flag and is used by both toggle actions.
- **Hi-res axis gain**: `AxisGesture` used to multiply an axis by
  `axis_multiplier` twice on hi-res axes (and cancel a negative multiplier's
  direction). `axis_multiplier` is now applied exactly once; the internal
  `_multiplier` only carries the device's hi-res capability multiplier.

## Configuration considerations

Initial device configuration must agree with the state the action expects:

- To boot in **ratchet** mode: `smartshift.on = true`, `hiresscroll.hires =
  false`, `hiresscroll.target = false`.
- To boot in **smooth** mode: `smartshift.on = false`, `hiresscroll.hires =
  true`, `hiresscroll.target = true`.

The `hiresscroll` `up` and `down` gestures are built during configuration
regardless of the initial `target` value, so `target` can be enabled later at
runtime. Define both as `Axis` gestures on `REL_WHEEL_HI_RES`:

```c
hiresscroll:
{
    hires: false;
    invert: false;
    target: false;
    up:
    {
        mode: "Axis";
        axis: "REL_WHEEL_HI_RES";
        axis_multiplier: 1.3;
    };
    down:
    {
        mode: "Axis";
        axis: "REL_WHEEL_HI_RES";
        axis_multiplier: -1.3;
    };
};
```

- `axis_multiplier` sign controls direction (positive for `up`, negative for
  `down`); its absolute value scales scroll speed and is applied once.
- `target: true` with no `up`/`down` gestures will divert the wheel without
  producing scroll output.
- `ToggleSmartHires` only changes the SmartShift active flag; threshold and
  torque settings are preserved.
- `invert` is independent of the toggle. Configure it to match the desired
  direction in both modes.

A minimal button binding:

```c
buttons: (
    {
        cid: 0xc3;
        action = { type: "ToggleSmartHires"; };
    }
);
```

Button CID listings and a complete device-specific configuration belong in
the host configuration (see the dotfiles repository).
