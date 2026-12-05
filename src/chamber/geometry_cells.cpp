#include "geometry_cells.hpp"

#include <algorithm>
#include <cmath>
#include <limits>

namespace dre::chamber {
namespace {
unsigned nearest(std::span<const CellSite> sites, Vec3 point, unsigned& queries) {
    unsigned winner = 0;
    double best = std::numeric_limits<double>::infinity();
    for (unsigned i = 0; i < sites.size(); ++i) {
        const double score = cell_score(sites[i],point);
        if (score < best) { best = score; winner = i; }
    }
    queries += sites.size();
    return winner;
}

double descending_root(double a, double b, double c) {
    constexpr auto miss = std::numeric_limits<double>::infinity();
    if (a == 0) return b < 0 ? -c/b : miss;
    if (b == 0 && c == 0 && a < 0) return 0;
    const double discriminant = b*b-4*a*c;
    if (discriminant <= 0) return miss;
    const double root = std::sqrt(discriminant);
    // These forms are algebraically identical; choose the one that avoids cancellation.
    return b >= 0 ? (-b-root)/(2*a) : 2*c/(-b+root);
}

bool stays_nonnegative(double a, double b, double c, double horizon) {
    if (a >= 0 && b >= 0) return true;
    const double linear = b*horizon;
    const double quadratic = a*horizon*horizon;
    // A quadratic stays in the convex hull of its Bernstein coefficients.
    // Keep near-zero controls on the root-solving path.
    const double margin = 64*std::numeric_limits<double>::epsilon()*
                          (std::abs(c)+std::abs(linear)+std::abs(quadratic)+1);
    return c+linear*.5 > margin && c+linear+quadratic > margin;
}

template<bool bounded>
CellContact trace_analytic(std::span<const CellSite> sites, Vec3 first, Vec3 ray, double begin,
                           CellContact contact) {
    const auto& owner = sites[contact.owner];
    const auto owner_offset = first-owner.center;
    const double weight = owner.inverse_weight_squared;
    const double along = weight*dot(owner_offset,ray);
    const double score = cell_score(owner,first);
    const double ray2 = dot(ray,ray);
    for (unsigned i = 0; i < sites.size(); ++i) {
        if (i == contact.owner) continue;
        const auto& site = sites[i];
        const auto offset = first-site.center;
        const double k = site.inverse_weight_squared;
        const double a = (k-weight)*ray2;
        const double b = 2*(k*dot(offset,ray)-along);
        const double c = cell_score(site,first)-score;
        ++contact.queries;
        if constexpr (bounded) {
            if (stays_nonnegative(a,b,c,contact.distance-begin)) {
                ++contact.rejected;
                continue;
            }
        }
        const double root = descending_root(a,b,c);
        if (root >= 0 && begin+root < contact.distance) {
            contact.distance = begin+root;
            contact.neighbor = i;
            contact.hit = true;
        }
    }
    return contact;
}
}

double cell_score(const CellSite& site, Vec3 point) {
    const auto offset = point-site.center;
    return dot(offset,offset)*site.inverse_weight_squared;
}

CellContact trace_cells(std::span<const CellSite> sites, Vec3 origin, Vec3 ray, double begin, double end,
                        CellTraversal traversal) {
    CellContact contact{end};
    if (sites.size() < 2 || end <= begin) return contact;

    const auto first = origin+ray*begin;
    contact.owner = nearest(sites,first,contact.queries);
    if (traversal == CellTraversal::sampled) {
        const unsigned steps = static_cast<unsigned>(std::ceil((end-begin)/.15));
        double prior = begin;
        for (unsigned i = 1; i <= steps; ++i) {
            const double t = begin+(end-begin)*i/steps;
            const auto owner = nearest(sites,origin+ray*t,contact.queries);
            if (owner != contact.owner) {
                double lo = prior, hi = t;
                for (unsigned iteration = 0; iteration < 24; ++iteration) {
                    const double middle = (lo+hi)*.5;
                    if (nearest(sites,origin+ray*middle,contact.queries) == contact.owner) lo = middle;
                    else hi = middle;
                }
                contact.distance = hi;
                contact.neighbor = nearest(sites,origin+ray*hi,contact.queries);
                contact.hit = true;
                break;
            }
            prior = t;
        }
        return contact;
    }

    return traversal == CellTraversal::bounded
        ? trace_analytic<true>(sites,first,ray,begin,contact)
        : trace_analytic<false>(sites,first,ray,begin,contact);
}

}
