"""Fixed probe inventory, shared by freezing, comparison, CTest and packaging."""
ORDINALS = dict(XC_AddFileSearchPath=312, XRes_EnableDelayLoad=1457, XRes_SetLoadFileCallback=1464,
                XImgSrc_LoadFile=997, XImgSrc_LoadFileRect=998, XImage_LoadFileAdaptive=956, XImage_LoadFileRect=957)
SEARCHES = ('default', 'initial', 'changed', 'a-b', 'b-a', 'preadd', 'duplicate-exact',
            'duplicate-slash', 'duplicate-case', 'absolute', 'missing')
STATE_SUITES = ('s1',) + tuple('search-' + name for name in SEARCHES) + ('extensions', 'delay', 'crop', 'locks', 'templates', 'lifecycle', 'reload')
RENDER_SCENES = tuple(f'load{loader}-dpi{dpi}-origin{origin}-'
                      f'{"delayed" if delayed else "immediate"}-{clip}'
                      for clip in ('full', 'cut') for loader in range(4) for dpi in (96, 144)
                      for origin in (16, 17) for delayed in (False, True)) + ('paint-retry-load0', 'paint-retry-load2')
SUITES = STATE_SUITES + RENDER_SCENES
PHASES = ('first', 'replaced', 'source-modified', 'frame-modified', 'peer-properties')


def captures(suite):
    if suite not in SUITES:
        raise ValueError('unknown file-input suite: ' + suite)
    if suite not in RENDER_SCENES:
        return set()
    return set(PHASES) | ({'retry'} if suite.startswith('paint-retry-') else set())


def required_calls(suite):
    common = {'XInitXCGUI', 'XExitXCGUI', 'XC_IsEnableD2D', 'XC_GetHandleCount'}
    if suite in RENDER_SCENES:
        return common | {'XWnd_Create', 'XWnd_Redraw', 'XListView_GetTemplateObject',
                         'XImgSrc_ModifyData', 'XImage_ModifyData', 'XRes_EnableDelayLoad',
                         'XRes_SetLoadFileCallback', 'XImage_SetScaleSize', 'XImage_SetSplitEqual',
                         'XImage_SetRotateAngle', 'XImage_SetTranColorEx'}
    if suite == 'templates':
        return common | {'XTemp_Load', 'XTemp_LoadEx', 'XTemp_List_GetCount', 'XTemp_Destroy',
                         'XC_AddFileSearchPath', 'XRes_EnableDelayLoad', 'XRes_SetLoadFileCallback'}
    if suite in ('lifecycle', 'reload'):
        return common | {'XImgSrc_LoadFile', 'XC_AddFileSearchPath', 'XRes_EnableDelayLoad', 'XRes_SetLoadFileCallback'}
    if suite == 's1':
        return common | {'XImgSrc_LoadFile', 'XImgSrc_GetGdiplusBitmap', 'XImgSrc_GetWicBitMap',
                         'XImage_GetGdiplusBitmap', 'XImage_GetWicBitMap', 'XImgSrc_GetWidth',
                         'XImgSrc_GetHeight', 'XImage_GetWidth', 'XImage_GetHeight'}
    if suite == 'crop':
        return common | {'XImgSrc_LoadFileRect', 'XImage_LoadFileRect'}
    return common | set(ORDINALS).difference({'XC_AddFileSearchPath', 'XRes_EnableDelayLoad', 'XRes_SetLoadFileCallback'})


if __name__ == '__main__':
    print(';'.join(SUITES))
