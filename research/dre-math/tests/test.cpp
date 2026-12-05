#include "dre/experiment.hpp"
#include <iostream>
using namespace dre::experiment;
int main() {
    Scene s;
    s.rebuild(0);
    Renderer r(80, 60);
    for (auto e : {Engine::Pythagorean, Engine::Euclidean}) {
        auto a = r.render(s, e).pixels;
        if (!r.queries)
            return 1;
        if (r.render(s, e).pixels != a || r.queries)
            return 2;
        if (r.render(s, e, 0, false).pixels != a)
            return 3;
        s.rebuild(10);
        if (r.render(s, e).pixels == a || !r.queries)
            return 4;
        auto b = r.render(s, e).pixels;
        if (r.render(s, e, 0, false).pixels != b)
            return 5;
        s.rebuild(0);
    }
    auto p = r.render(s, Engine::Pythagorean).pixels;
    auto q = r.render(s, Engine::Euclidean).pixels;
    if (p == q)
        return 6;
    Scene original;
    original.rebuild(0);
    Scene replacement;
    replacement.rebuild(10);
    const auto before = r.render(original, Engine::Pythagorean).pixels;
    original = replacement;
    const auto after = r.render(original, Engine::Pythagorean).pixels;
    if (!r.queries || after == before ||
        r.render(original, Engine::Pythagorean, 0, false).pixels != after)
        return 7;
    if (r.render(replacement, Engine::Pythagorean).pixels != after || r.queries)
        return 8;
    std::cout << "render, invalidation and reuse checks passed\n";
}
