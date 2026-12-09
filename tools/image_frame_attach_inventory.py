"""Immutable input inventory shared by runner, freezer and package verifier."""
CASES = (
    'empty-null', 'empty-frame', 'empty-invalid', 'empty-source', 'empty-destroyed',
    'frame-null', 'frame-refs0-null', 'frame-refs0-noauto-null',
    'same-frame-refs0', 'same-frame-refs1', 'same-invalid', 'same-source', 'same-destroyed',
    'source-null', 'invalid-frame', 'destroyed-frame', 'frame-source', 'frame-invalid',
    'replace-independent', 'replace-shared', 'replace-refs0', 'replace-refs0-noauto',
    'empty-alias', 'same-alias', 'alias-base-lastref', 'base-alias-lastref',
    'base-alias-held', 'base-alias-refs0-noauto', 'source-alias-same',
    'replace-shared-native', 'replace-independent-native',
)
PHASES = ('before', 'after', 'cleared')
HANDLES = ('a', 'b', 'source_a', 'source_b')
INPUTS = dict(zip(CASES, (
    ('zero', 'zero'), ('zero', 'a'), ('zero', 'invalid'), ('zero', 'source_a'), ('zero', 'a'),
    ('a', 'zero'), ('a', 'zero'), ('a', 'zero'),
    ('a', 'a'), ('a', 'a'), ('invalid', 'invalid'), ('source_a', 'source_a'), ('a', 'a'),
    ('source_a', 'zero'), ('invalid', 'b'), ('a', 'b'), ('a', 'source_a'), ('a', 'invalid'),
    ('a', 'b'), ('a', 'b'), ('a', 'b'), ('a', 'b'),
    ('zero', 'alias_a'), ('alias_a', 'alias_a'), ('alias_a', 'a'), ('a', 'alias_a'),
    ('a', 'alias_a'), ('a', 'alias_a'), ('alias_source_a', 'alias_source_a'),
    ('a', 'b'), ('a', 'b'),
), strict=True))
REQUIRED_CALLS = {'XInitXCGUI', 'XExitXCGUI', 'XC_IsEnableD2D', 'XC_GetHandleCount', 'XObj_GetTypeBase',
                  'XImgSrc_LoadFromData', 'XImage_LoadSrc', 'XImage_EnableAutoDestroy',
                  'XImage_GetRefCount', 'XImgSrc_GetRefCount', 'ImgFrame_Attach', 'ImgFrame_Attach@22'}

if __name__ == '__main__':
    print(';'.join(CASES))
