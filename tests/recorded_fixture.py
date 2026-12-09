"""Find offline comparison recordings without requiring private test data."""

from unittest import SkipTest


def require_recording(path):
    if not path.is_file():
        raise SkipTest(f'Comparison recording not distributed: {path.name}')
    return path
