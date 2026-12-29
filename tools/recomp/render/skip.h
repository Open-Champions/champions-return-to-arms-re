// skip.h - leaving the 3-D scene of a late picture out (nothing but FrameLists: no graphics calls).
//
// Where the graphics card needs longer than a period for a scene, the lists pile up behind
// the drawing thread, the decoder waits for a place, and the game waits for the decoder: the
// game runs slow, and with it everybody in a lockstep game.  The game does not need the
// pictures; this says which of the work can be left out without a trace in a later picture.
//
// The game makes a picture in three lists: list k clears the scene's surface and draws the
// scene, list k+1 begins by copying that surface to one of the two display surfaces (and then
// clears it for its own scene), list k+2 shows the copy.  So the scene of list k is left out only when
//   - the list behind it is there already and is of that form: first copies out of the scene's
//     surface, then a clear of all of it, colour and depth;
//   - nothing in list k copies the scene to another surface after drawing it.
// Then what the scene's surface holds after list k is read by those copies alone.  They are
// left out too, the display surface keeps the picture it had, and the list that shows it is
// not to be presented (Result::show_stale).  Every other command is carried out: textures,
// surfaces kept over several pictures and the characters' shadows are as they would have been.
#pragma once
#include "backend.h"

#include <algorithm>
#include <map>
#include <set>

namespace render {

struct SceneSkipper {
    struct Result { bool scene_left_out = false, show_stale = false; };
    enum { MOST = 4 };                  // scenes left out one after another, at most: a picture is always on its way
    int in_a_row = 0;
    uint64_t left_out = 0;
    // Scenes are being left out: the pictures that are drawn are worth showing, late or not.
    bool lately() const { return since <= 2 * MOST; }

    // `next`: the list behind this one (null: not there yet).  `late`: this one's work is to be
    // left out if it can be.  Commands that are left out are taken off the list.
    Result pass(FrameList& frame, const FrameList* next, bool late) {
        for (const TargetInfo& t : frame.targets) sizes[t.id] = {t.width, t.height};
        Result result;
        size_t begins = 0;
        const uint32_t scene = scene_of(frame, begins);
        bool leave_out = false;
        if (scene && late && in_a_row < MOST && next) {
            size_t next_begins = 0;
            leave_out = scene_of(*next, next_begins) == scene && !resized(*next, scene);
            for (size_t k = begins; leave_out && k < frame.commands.size(); k++)
                if (reads(frame.commands[k], scene)) leave_out = false;
        }
        bool dropped = false;
        for (size_t k = 0; k < frame.commands.size(); k++) {
            DrawCmd& c = frame.commands[k];
            if (c.kind == CMD_DRAW && !c.count) continue;
            if (scene && k >= begins && c.target == scene) {
                if (leave_out) { c.count = 0; c.kind = CMD_DRAW; dropped = true; }
                else stale.erase(scene);                                // (its first command clears it)
                continue;
            }
            if (scene && k < begins && stale.count(scene)) {            // a copy of a scene that was not drawn
                stale.insert(c.target);
                c.count = 0; c.kind = CMD_DRAW; dropped = true;
                continue;
            }
            if (!stale.empty()) stale.erase(c.target);
        }
        if (leave_out) { stale.insert(scene); in_a_row++; left_out++; since = 0; }
        else if (since <= 2 * MOST) since++;
        if (scene && !leave_out) in_a_row = 0;
        if (dropped) compact(frame);
        for (uint32_t id : frame.dead_targets) { stale.erase(id); sizes.erase(id); }
        result.scene_left_out = leave_out;
        result.show_stale = frame.show_target && stale.count(frame.show_target);
        // a game that stops making pictures and leaves one of these on the screen: it is shown
        stale_shown = result.show_stale ? stale_shown + 1 : 0;
        if (stale_shown > MOST + 2) result.show_stale = false;
        return result;
    }

  private:
    struct Size { int width, height; };
    std::map<uint32_t, Size> sizes;
    std::set<uint32_t> stale;           // surfaces that hold an older picture than they should
    int stale_shown = 0;
    int since = 2 * MOST + 1;           // lists since a scene was left out

    static bool reads(const DrawCmd& c, uint32_t target) {
        return c.texture == target && (c.kind == CMD_COPY || (c.tex_is_target && c.count));
    }
    static bool resized(const FrameList& f, uint32_t target) {
        for (const TargetInfo& t : f.targets) if (t.id == target) return true;
        return false;
    }
    // The surface a list clears and draws its scene into, when the list is of the form above
    // (0: it is not); `begins`: the command that clears it.
    uint32_t scene_of(const FrameList& f, size_t& begins) const {
        size_t k = 0;
        uint32_t from = 0;
        for (; k < f.commands.size(); k++) {
            const DrawCmd& c = f.commands[k];
            if (c.kind == CMD_DRAW && !c.count) continue;
            bool copy = c.kind == CMD_COPY || c.tex_is_target;
            if (!copy) break;
            if ((from && c.texture != from) || c.target == c.texture) return 0;
            from = c.texture;
        }
        if (k == f.commands.size()) return 0;
        const DrawCmd& c = f.commands[k];
        if ((from && c.target != from) || !clears(f, c)) return 0;
        begins = k;
        return c.target;
    }
    bool clears(const FrameList& f, const DrawCmd& c) const {
        auto size = sizes.find(c.target);
        if (size == sizes.end()) return false;
        const int w = size->second.width, h = size->second.height;
        if (c.kind != CMD_DRAW || c.made_by != 2 || c.prim != PK_TRIANGLES || c.texture || c.blend || c.alpha_test || c.mask_rgb || c.mask_a
            || !c.depth_write || (c.depth_test && c.ztst != 1) || c.count % 6 || (size_t)c.first + c.count > f.vertices.size()) return false;
        if (c.scissor_moved ? c.scissor_x[0] > 0 || c.scissor_x[1] < w : c.scissor[0] > 0 || c.scissor[2] < w) return false;
        if (c.scissor[1] > 0 || c.scissor[3] < h) return false;
        // upright strips side by side, each the whole height, from the left edge to the right
        std::vector<std::pair<float, float>> strips;
        for (uint32_t v = c.first; v < c.first + c.count; v += 6) {
            float x0 = f.vertices[v].x, x1 = x0, y0 = f.vertices[v].y, y1 = y0;
            for (uint32_t k = 1; k < 6; k++) {
                const Vertex& p = f.vertices[v + k];
                x0 = std::min(x0, p.x); x1 = std::max(x1, p.x); y0 = std::min(y0, p.y); y1 = std::max(y1, p.y);
            }
            if (y0 > 0 || y1 < h) return false;
            strips.push_back({x0, x1});
        }
        std::sort(strips.begin(), strips.end());
        float covered = 0;
        for (const auto& s : strips) { if (s.first > covered) return false; covered = std::max(covered, s.second); }
        return covered >= w;
    }
    // Only the vertices of what is left are handed to the graphics card.
    static void compact(FrameList& f) {
        std::vector<Vertex> kept;
        std::vector<DrawCmd> commands;
        for (DrawCmd& c : f.commands) {
            if (c.kind == CMD_DRAW) {
                if (!c.count) continue;
                size_t at = kept.size();
                kept.insert(kept.end(), f.vertices.begin() + c.first, f.vertices.begin() + c.first + c.count);
                c.first = (uint32_t)at;
            }
            commands.push_back(c);
        }
        f.vertices.swap(kept);
        f.commands.swap(commands);
    }
};

}  // namespace render
