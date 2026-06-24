## Development Phases

### Phase 1 — Native Background App Foundation

Build the minimum native Windows application shell.

**Goals:**

* Create a lightweight C++20 Win32 application.
* Run as a background utility rather than a normal foreground app.
* Add a system tray icon with a basic context menu.
* Support clean startup, shutdown, and logging.

**Features to implement:**

* `WinMain` entry point.
* Win32 message loop.
* Tray icon using the Windows notification area.
* Tray right-click menu with:

  * Show/Hide Overlay
  * Settings
  * Quit
* Basic app configuration loading.
* Basic logging to a local file.

**Completion criteria:**

* The app launches without showing a normal window.
* The tray icon appears.
* The app can be exited cleanly from the tray menu.
* CPU usage should be near zero while idle.

---

### Phase 2 — Global Hotkey and Overlay Window

Implement the core overlay behaviour.

**Goals:**

* Register a global keyboard shortcut.
* Toggle a transparent topmost overlay window when the shortcut is pressed.
* Keep the overlay hidden when not in use.

**Features to implement:**

* Global hotkey registration using Win32.
* Hotkey conflict/error handling.
* Transparent borderless overlay window.
* Always-on-top behaviour.
* Show/hide overlay toggle.
* Escape key hides the overlay.
* Overlay should not appear in the taskbar.

**Completion criteria:**

* Pressing the hotkey shows the overlay.
* Pressing the hotkey again hides the overlay.
* The overlay appears above normal desktop windows.
* The overlay does not behave like a normal app window.
* The app remains lightweight when the overlay is hidden.

---

### Phase 3 — Direct2D/DirectWrite Rendering Layer

Build the custom rendering system for the overlay.

**Goals:**

* Render the overlay UI without using a heavyweight UI framework.
* Use Direct2D for graphics and DirectWrite for text.
* Prepare the rendering layer for future draggable gadgets.

**Features to implement:**

* Direct2D device/context setup.
* DirectWrite text rendering setup.
* Basic drawing utilities:

  * rectangles
  * rounded rectangles
  * borders
  * text
  * simple icons/shapes
* Theme colour support.
* Basic render invalidation system.
* Event-driven redraws instead of a permanent 60 FPS loop.

**Completion criteria:**

* The overlay can draw a basic test panel.
* Text renders clearly.
* Colours can be loaded from config.
* The renderer only redraws when needed.
* CPU usage remains low when the overlay is visible but idle.

---

### Phase 4 — Gadget System and Interaction

Create the internal gadget/widget engine.

**Goals:**

* Represent each overlay gadget as a C++ object.
* Allow gadgets to be drawn, dragged, resized, toggled, and saved.
* Implement custom input dispatch inside the overlay.

**Features to implement:**

* Base `Widget`/`Gadget` class.
* `WidgetManager` to manage all gadgets.
* Gadget properties:

  * ID
  * type
  * position
  * size
  * visibility
  * z-index
  * locked/pinned state
* Mouse hit-testing.
* Dragging support.
* Resizing support.
* Z-order handling.
* Click-through behaviour outside gadgets.
* Basic layout snapping.

**Completion criteria:**

* At least one sample gadget can be moved around the overlay.
* Gadgets receive mouse input correctly.
* Clicking outside gadgets does not block normal desktop use.
* Gadget positions update visually while dragging.
* The system is ready for real gadgets such as Timer, Todo List, Planner, and Calculator.

---

### Phase 5 — Built-in Gadgets and Local Persistence

Implement the first useful gadgets and save their state locally.

**Goals:**

* Add practical built-in gadgets.
* Save gadget positions, settings, and visibility.
* Restore layout after restarting the app.

**Features to implement:**

* Timer gadget.
* Todo-list gadget.
* Calculator gadget.
* Basic day planner gadget.
* JSON-based storage for:

  * app settings
  * hotkey
  * theme colours
  * gadget layout
  * gadget visibility
* Optional SQLite storage for more complex todo/planner data.
* Debounced saving so the app does not write to disk every frame while dragging.

**Completion criteria:**

* Gadgets are useful, movable, and toggleable.
* User layout is restored after restarting the app.
* Timer state and todo data can be saved.
* Storage is reliable and does not noticeably affect performance.
* The app remains usable as a 24/7 background utility.

---

### Phase 6 — Optimisation, Polish, and Finalisation

Finish the app into a lightweight usable Windows utility.

**Goals:**

* Improve performance and reliability.
* Prepare the app for regular daily use.

**Features to implement:**

* Start with Windows option.
* Multi-monitor support.
* DPI scaling support.
* Performance measurement:

  * idle CPU usage
  * memory usage
  * overlay show/hide latency
  * redraw frequency
* Optimise rendering:

  * cache brushes
  * cache text formats
  * avoid unnecessary redraws
  * pause inactive updates
  * redraw only dirty regions where possible

**Completion criteria:**

* The overlay works correctly on different monitor/DPI setups.
* Idle CPU usage is near zero.
* Memory usage remains low.
* Hotkey response feels instant.
* The app is stable enough to run continuously in the background.

---

### Phase 7 — Settings UI and Customisation

Provide a user interface for configuration accessible from the system tray.

**Goals:**

* Add user-facing customisation.
* Create a settings dialog accessible via the tray icon context menu.

**Features to implement:**

* Win32 Settings Dialog accessible from the tray.
* Customisable hotkey input.
* Customisable theme colour input.
* Overlay opacity slider/input.
* Enable/disable individual gadgets.
* Reset layout option.

**Completion criteria:**

* The app can be configured without editing JSON files manually.
* Settings apply immediately or upon hitting 'Apply/Save'.

