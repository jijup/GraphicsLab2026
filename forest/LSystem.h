#pragma once
#include <map>
#include <string>
#include <vector>
#include "Helpers/ShaderHelper.h"

/// L-systems, as in the L-systems lecture. Task 3 is in this file.
///
/// An L-system has an axiom (the start string) and rules that replace a symbol by a string.
/// After a few rounds of rewriting, a turtle reads the string and draws the tree.
/// Symbols the turtle does not know (such as X or A) are only there to grow; it skips them.

struct LSystem {
    std::string axiom;
    std::map<char, std::string> rules;   ///< symbol -> what replaces it; symbols with no rule stay as they are
    int iterations;
    float turn;          ///< degrees, for + - & ^
    float roll;          ///< degrees, for /
    float length;        ///< length of the first F
    float radius;        ///< radius of the trunk
    float lengthDecay;   ///< each new branch is this much shorter ...
    float radiusDecay;   ///< ... and this much thinner than the branch it grows from
    float leafSize;      ///< size of a leaf cluster
};

/// Rewrites the axiom: in every iteration, every symbol of the string is replaced at the same time.
inline std::string rewrite(const LSystem& ls) {
    std::string s = ls.axiom;
    ///TODO Task 3a: Repeat ls.iterations times:
    //   build a new, empty string; go through s symbol by symbol; if the symbol has a rule
    //   (ls.rules.count(c) == 1), append the rule (ls.rules.at(c)), otherwise append the symbol itself.
    //   Then s becomes the new string.
    // Do not change s while you read it: all the symbols of one iteration are rewritten together.
    return s;
}

/// The 3D turtle: reads the string and returns one matrix per branch and one per leaf cluster.
///
/// The turtle is a frame T (an affine transform): its origin is where the turtle is, and its
/// local z axis is the direction it is heading. It starts at the origin, heading up (+z).
/// A branch matrix maps the unit cylinder of TreeMesh.h (radius 1, from z = 0 to z = 1)
/// onto the branch. A leaf matrix places the leaf cluster of TreeMesh.h.
///
///   F   draw a branch: the cylinder scaled to (radius, radius, length) in the frame T,
///       then move forward by length along the local z axis
///   +   turn by  turn degrees around the local x axis
///   -   turn by -turn degrees around the local x axis
///   &   pitch by  turn degrees around the local y axis
///   ^   pitch by -turn degrees around the local y axis
///   /   roll by roll degrees around the local z axis (the heading)
///   [   push the state (T, length, radius); the new branch is shorter and thinner
///   ]   if the branch ends here, put a leaf cluster; then pop the state
inline void turtle(const std::string& s, const LSystem& ls,
                   std::vector<Mat4x4>& branches, std::vector<Mat4x4>& leaves) {
    branches.clear();
    leaves.clear();
    const float deg = 3.14159265f / 180.0f;   // degrees to radians
    const float a = ls.turn * deg, r = ls.roll * deg;

    struct State { Transform T; float length, radius; };
    State st = { Transform::Identity(), ls.length, ls.radius };
    std::vector<State> stack;
    bool tip = false;   ///< true when the last thing drawn was a branch, so the turtle is at its end

    ///TODO Task 3b: Read s symbol by symbol, with a switch on the symbol.
    // Transform is an Eigen affine transform (Helpers/ShaderHelper.h). Multiplying on the RIGHT
    // applies a change in the turtle's own frame:
    //   st.T = st.T * Eigen::AngleAxisf(a, Vec3::UnitX());          turn around the local x axis
    //   st.T = st.T * Eigen::Translation3f(0, 0, st.length);       move forward
    //   (st.T * Eigen::Scaling(x, y, z)).matrix()                   a Mat4x4 for a scaled shape at the turtle
    //
    //   F: push_back the branch matrix, with the scaling (st.radius, st.radius, st.length),
    //      then move forward, and set tip = true.
    //   + - & ^ /: rotate, as in the table above (& and ^ use UnitY, / uses UnitZ and r).
    //   [: stack.push_back(st); then st.length *= ls.lengthDecay and st.radius *= ls.radiusDecay;
    //      set tip = false.
    //   ]: if tip, push_back a leaf matrix, with the scaling (ls.leafSize, ls.leafSize, ls.leafSize).
    //      Then st = stack.back(), stack.pop_back(), and tip = false.
    //   anything else: do nothing.
    // After the loop, if tip is still true, put one more leaf: the top of the tree.
    (void)s; (void)a; (void)r; (void)st; (void)stack; (void)tip;   // remove this line: it only hides the warnings
}
