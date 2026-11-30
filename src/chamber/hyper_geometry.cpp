#include "dre/hyper/geometry.hpp"
#include <algorithm>
#include <numbers>
#include <stdexcept>

namespace dre::hyper {
namespace {
constexpr double epsilon = 1e-8;
constexpr Provider registry[]{
    {Kind::sphere,"HYPERSPHERE","ANALYTIC IMPLICIT","RADIUS, RINGS","SECTION, PROJECT, DISTANCE","FINITE RADIUS AND EXTERNAL PERSPECTIVE EYE",4,0,0,0,0,1},
    {Kind::cube,"TESSERACT","EUCLIDEAN CONVEX POLYTOPE","SCALE, SIX ANGLES","SECTION, PROJECT, INCIDENCE","CONVEX HULL VISUALIZATION",4,16,32,24,8,2},
    {Kind::simplex,"5-CELL","EUCLIDEAN CONVEX POLYTOPE","SCALE, SIX ANGLES","SECTION, PROJECT, INCIDENCE","CONVEX HULL VISUALIZATION",4,5,10,10,5,1},
};
Point sub(Point a, Point b) { return {a[0]-b[0],a[1]-b[1],a[2]-b[2]}; }
Point cross(Point a, Point b) {
    return {a[1]*b[2]-a[2]*b[1],a[2]*b[0]-a[0]*b[2],a[0]*b[1]-a[1]*b[0]};
}
void unique_point(std::vector<Point>& points, Point p) {
    if (std::ranges::none_of(points,[&](Point q) { return distance(p,q) < epsilon; })) points.push_back(p);
}

// A supporting plane is processed once even when several triples lie on it.
void hull(Mesh& mesh, const std::vector<Point>& points) {
    struct Plane { Point normal; double offset; };
    std::vector<Plane> seen;
    for (std::size_t a=0;a<points.size();++a)
        for (std::size_t b=a+1;b<points.size();++b)
            for (std::size_t c=b+1;c<points.size();++c) {
                auto normal = normalize(cross(sub(points[b],points[a]),sub(points[c],points[a])));
                if (!normal) continue;
                auto n = *normal;
                double d = dot(n,points[a]);
                bool positive=false, negative=false;
                for (const auto p : points) {
                    const auto side = dot(n,p)-d;
                    positive |= side > epsilon;
                    negative |= side < -epsilon;
                }
                if (positive == negative) continue;
                if (positive) { for (auto& component : n) component = -component; d = -d; }
                if (std::ranges::any_of(seen,[&](auto p) {
                    return distance(n,p.normal)<epsilon && std::abs(d-p.offset)<epsilon;
                })) continue;
                seen.push_back({n,d});
                std::vector<Point> face;
                Point center{};
                for (auto p : points) if (std::abs(dot(n,p)-d)<epsilon) {
                    face.push_back(p);
                    for (unsigned i=0;i<3;++i) center[i]+=p[i];
                }
                for (auto& x : center) x /= face.size();
                const auto u=normalize(cross(n,std::abs(n[0])<.8 ? Point{1,0,0} : Point{0,1,0})).value();
                const auto v=cross(n,u);
                const auto flatten=[&](Point p) { p=sub(p,center); return std::array{dot(p,u),dot(p,v)}; };
                std::ranges::sort(face,{},flatten);
                const auto turn=[&](Point a,Point b,Point c) {
                    const auto p=flatten(a), q=flatten(b), r=flatten(c);
                    return (q[0]-p[0])*(r[1]-p[1])-(q[1]-p[1])*(r[0]-p[0]);
                };
                std::vector<Point> boundary;
                const auto add=[&](Point p,std::size_t floor) {
                    while (boundary.size()>=floor+2 && turn(boundary[boundary.size()-2],boundary.back(),p)<=epsilon)
                        boundary.pop_back();
                    boundary.push_back(p);
                };
                for (auto p : face) add(p,0);
                const auto lower=boundary.size()-1;
                for (auto it=face.rbegin()+1;it!=face.rend();++it) add(*it,lower);
                boundary.pop_back();
                for (std::size_t i=2;i<boundary.size();++i)
                    mesh.triangles.push_back({boundary[0],boundary[i-1],boundary[i]});
            }
}

void sphere_mesh(Mesh& mesh, double r, unsigned rings) {
    if (!(r > epsilon)) return;
    const unsigned columns = rings*2;
    const auto point=[&](unsigned row,unsigned column) -> Point {
        if (row==0 || row==rings) return {0,row==0 ? r : -r,0};
        const auto latitude=std::numbers::pi*row/rings, longitude=2*std::numbers::pi*(column%columns)/columns;
        return {r*std::sin(latitude)*std::cos(longitude),r*std::cos(latitude),r*std::sin(latitude)*std::sin(longitude)};
    };
    const auto add=[&](Point a,Point b,Point c) {
        if (dot(cross(sub(b,a),sub(c,a)),a)<0) std::swap(b,c);
        mesh.triangles.push_back({a,b,c});
    };
    for (unsigned y=0;y<rings;++y) for (unsigned x=0;x<columns;++x) {
        if (y!=0) add(point(y,x),point(y+1,x),point(y,x+1));
        if (y+1!=rings) add(point(y,x+1),point(y+1,x),point(y+1,x+1));
    }
}
} // namespace

std::span<const Provider> providers() { return registry; }
std::optional<double> sphere_section(double r,double w) {
    if (!(r>0) || !std::isfinite(r) || !std::isfinite(w) || std::abs(w)>r) return {};
    return std::sqrt(r-std::abs(w))*std::sqrt(r+std::abs(w));
}
double sphere_distance(Point4 point,double radius) { return magnitude(point)-radius; }
namespace {
struct Rotation {
    unsigned a,b;
    double cosine,sine;
};
std::array<Rotation,6> rotations(const Settings& settings) {
    constexpr unsigned axes[][2]{{0,1},{0,2},{1,2},{0,3},{1,3},{2,3}};
    std::array<Rotation,6> result;
    for (unsigned i=0;i<result.size();++i) {
        const auto angle=settings.angles[i];
        result[i]={axes[i][0],axes[i][1],std::cos(angle),std::sin(angle)};
    }
    return result;
}
Point4 apply_rotations(Point4 p,const std::array<Rotation,6>& basis) {
    for (const auto& r : basis) rotate(p,r.a,r.b,r.cosine,r.sine);
    return p;
}
}
Point4 transformed(Point4 p,const Settings& settings) {
    return apply_rotations(p,rotations(settings));
}
const Polytope& polytope(Kind kind) {
    static const auto cube=[] {
        Polytope result;
        for (unsigned i=0;i<16;++i) {
            Point4 p;
            for (unsigned j=0;j<4;++j) {
                p[j]=i&(1u<<j) ? 1 : -1;
                if (!(i&(1u<<j))) result.edges.push_back({i,i|(1u<<j)});
            }
            result.vertices.push_back(p);
        }
        for (unsigned axis=0;axis<4;++axis) {
            for (unsigned side=0;side<2;++side) {
                std::uint16_t mask=0;
                for (unsigned i=0;i<16;++i) if ((i>>axis&1)==side) mask |= 1u<<i;
                result.cells.push_back(mask);
            }
            for (unsigned other=axis+1;other<4;++other)
                for (unsigned sides=0;sides<4;++sides) {
                    std::uint16_t mask=0;
                    for (unsigned i=0;i<16;++i)
                        if ((i>>axis&1)==(sides&1) && (i>>other&1)==(sides>>1)) mask |= 1u<<i;
                    result.faces.push_back(mask);
                }
        }
        return result;
    }();
    static const auto simplex=[] {
        Polytope result;
        // Centered orthonormal basis for the sum-zero subspace of R5.
        for (unsigned i=0;i<5;++i) {
            Point4 p{};
            for (unsigned j=0;j<4;++j) {
                const double factor=std::sqrt(1.25/((j+1)*(j+2)));
                p[j]=i<=j ? factor : i==j+1 ? -(j+1.)*factor : 0;
            }
            result.vertices.push_back(p);
            result.cells.push_back(static_cast<std::uint16_t>(31^(1u<<i)));
            for (unsigned j=i+1;j<5;++j) {
                result.edges.push_back({i,j});
                for (unsigned k=j+1;k<5;++k)
                    result.faces.push_back(static_cast<std::uint16_t>((1u<<i)|(1u<<j)|(1u<<k)));
            }
        }
        return result;
    }();
    if (kind==Kind::cube) return cube;
    if (kind==Kind::simplex) return simplex;
    throw std::invalid_argument("implicit provider has no polytope");
}

Mesh generate(const Settings& s) {
    if (!(s.radius>0 && s.radius<=100 && std::isfinite(s.w) && s.eye>0 && std::isfinite(s.eye)) ||
        !std::ranges::all_of(s.angles,[](double a){return std::isfinite(a);}))
        throw std::invalid_argument("invalid Hypergeometry parameters");
    Mesh result;
    if (s.kind==Kind::sphere) {
        auto radius=s.view==View::section ? sphere_section(s.radius,s.w) : std::optional{s.radius};
        if (s.view==View::perspective) {
            if (s.eye<s.radius+.25) return result;
            const auto ratio=s.radius/s.eye;
            radius=s.radius/std::sqrt(1-ratio*ratio);
        }
        if (radius) sphere_mesh(result,*radius,std::clamp(s.rings,4u,32u));
        return result;
    }
    const auto& source=polytope(s.kind);
    std::vector<Point4> vertices;
    vertices.reserve(source.vertices.size());
    const auto basis=rotations(s);
    for (auto p : source.vertices) {
        for (auto& x : p) x*=s.radius;
        vertices.push_back(apply_rotations(p,basis));
    }
    constexpr Point4 normal{0,0,0,1};
    constexpr double near=.25;
    const auto plane=s.view==View::section ? s.w : s.eye-near;
    std::vector<Point> points;
    const auto emit=[&](Point4 p) {
        if (s.view==View::perspective) {
            if (auto q=perspective(p,s.eye,near-1e-12)) unique_point(points,*q);
        } else unique_point(points,orthographic(p));
    };
    for (const auto p : vertices)
        if (s.view==View::orthographic || (s.view==View::perspective && p[3]<=plane) ||
            (s.view==View::section && std::abs(p[3]-plane)<epsilon)) emit(p);
    if (s.view!=View::orthographic) for (auto [a,b] : source.edges) {
        ++result.intersections;
        if (auto q=intersect(vertices[a],vertices[b],normal,plane)) emit(*q);
    }
    hull(result,points);
    return result;
}

const Mesh& Cache::get(const Settings& settings,bool retain) {
    auto dependencies=settings;
    if (dependencies.kind==Kind::sphere) dependencies.angles={};
    else dependencies.rings=0;
    if (dependencies.view!=View::section) dependencies.w=0;
    if (dependencies.view!=View::perspective) dependencies.eye=4;
    if (retain && key_==dependencies) { ++hits; return mesh_; }
    auto next=generate(dependencies);
    if (key_ && key_!=dependencies) ++invalidations;
    intersections+=next.intersections;
    ++misses;
    mesh_=std::move(next);
    key_=dependencies;
    return mesh_;
}
void Cache::invalidate() {
    if (key_) ++invalidations;
    key_.reset();
}
} // namespace dre::hyper
