#pragma once

#include "engine/render/canvas_display_list.h"
#include "engine/render/canvas_space.h"
#include "engine/render/render_view.h"

namespace celeste::render {

void extractCanvasSpace(const CanvasSpace &space, const View2D &view,
                        bool pixelSnap, CanvasDisplayList &out);

} // namespace celeste::render
