# MultiMesh canvas bounds regression

Open this standalone project in Godot 4.8 and run the main scene with a rendering driver. The two transparent subviewports share one 2D MultiMesh. No external assets or resource imports are required.

The first bulk upload places a 12 × 12 quad outside both viewports before either item enters the tree. After the first few frames the parents move. New buffers bring the quad on screen, move it off screen, leave a single column visible in the first view, then return it to the interior. The last stages exercise a valid custom bound, restoring automatic bounds, replacing a resource, and detaching it.

Each stage waits for three draws. The script compares the nontransparent area, exact pixel bounds, and an interior alpha sample with the expected integer geometry. Fully offscreen or unbound items must not contribute canvas primitives. A missing image fails its check. The script never requests a manual redraw or reads a cached renderer bound.

The project prints a JSON report with nine stages and two views per stage. A successful standalone run reports 18 checks and zero failures, then exits with code 0. A mismatch exits with code 1. Headless execution exits with code 2. Readback is for correctness checks only. The renderer and hardware may affect reproducibility.
