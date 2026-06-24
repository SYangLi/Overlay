# Overlay

Steam overlay is an interface that opens up above steam game windows on the screen after the shortcut of Shift+Tab is pressed. It allows draggable 'gadgets' such as timers, achievement list that the user can interact with. 

I want to create a windows (and potentially Mac) app that does a similar things: It will open an overlay after a shortcut is pressed, that will have gadgets such as timers, day planner, todo-list, calculator etc. However, my app should be a 24/7 app open on the computer that is targeted for general usage and not just for game overlay. I want to know the framework etc. that I should develop this app with.




Functionality:
-Tray app
-Transparent overlay
-Draggable & toggleable 'Gadgets'

Usability:
-Setting from tray
-Customisable colours
-Customisable hotkey



To achieve a lightweight and fast app:
C++20
Win32 API
Direct2D
DirectWrite
DirectComposition / DWM
SQLite or simple JSON storage

Overall Structure:
1. Native tray app
2. Global hotkey
3. Transparent topmost overlay window
4. Draw one rectangle with Direct2D
5. Add draggable TimerWidget
6. Add persistence
7. Add TodoWidget
8. Add click-through background
9. Add multi-monitor support
10. Add settings window


