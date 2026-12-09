"""Identity for an explicitly configured comparison or a redacted recording."""

import os
import re


RECORDED_REFERENCE = 'recorded-reference'
ORIGINAL_SHA256 = os.environ.get('XCGUI_REFERENCE_SHA256', RECORDED_REFERENCE)
if ORIGINAL_SHA256 != RECORDED_REFERENCE and not re.fullmatch(r'[0-9a-f]{64}', ORIGINAL_SHA256):
    raise ValueError('XCGUI_REFERENCE_SHA256 must be a lowercase SHA-256 digest')
