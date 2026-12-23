//========= Copyright Valve Corporation, All rights reserved. ============//
//                       TOGL CODE LICENSE
//
//  Copyright 2011-2014 Valve Corporation
//  All Rights Reserved.
//
//  Permission is hereby granted, free of charge, to any person obtaining a copy
//  of this software and associated documentation files (the "Software"), to deal
//  in the Software without restriction, including without limitation the rights
//  to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
//  copies of the Software, and to permit persons to whom the Software is
//  furnished to do so, subject to the following conditions:
//
//  The above copyright notice and this permission notice shall be included in
//  all copies or substantial portions of the Software.
//
//  THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
//  IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
//  FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
//  AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
//  LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
//  OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN
//  THE SOFTWARE.
//

#ifndef RENDERMECHANISM_H
#define RENDERMECHANISM_H

#undef PROTECTED_THINGS_ENABLE

#define DONT_DEFINE_BOOL
#include <SDL2/SDL_opengl.h>
#include "tier0/basetypes.h"
#include "tier0/platform.h"

#include "appframework/MetalRenderer.h"
#include "tomt/linuxwin/glmdebug.h"
#include "tomt/linuxwin/glbase.h"
#include "tomt/linuxwin/glentrypoints.h"
#include "tomt/linuxwin/glmdisplay.h"
#include "tomt/linuxwin/glmdisplaydb.h"
#include "tomt/linuxwin/glmgrbasics.h"
#include "tomt/linuxwin/glmgrext.h"
#include "tomt/linuxwin/cglmbuffer.h"
#include "tomt/linuxwin/cglmtex.h"
#include "tomt/linuxwin/cglmfbo.h"
#include "tomt/linuxwin/cglmprogram.h"
#include "tomt/linuxwin/cglmquery.h"
#include "tomt/linuxwin/glmgr.h"
#include "tomt/linuxwin/dxabstract_types.h"
#include "tomt/linuxwin/dxabstract.h"

#endif // RENDERMECHANISM_H
