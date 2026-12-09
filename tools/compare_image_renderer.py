"""Strict full RGB for center, transparency, outer clipping and repeated paint."""
from compare_image_center import STAGES, main

RENDERER_STAGES = STAGES | {'alpha96', 'alpha144', 'outer-clip96', 'outer-clip144'}

if __name__ == '__main__':
    raise SystemExit(main(RENDERER_STAGES))
