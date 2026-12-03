#include "MiniGameEngine/Math/Delaunay3D.h"

#include <cmath>
#include <queue>
#include <unordered_map>
#include <unordered_set>

namespace mge
{
    Delaunay3DResult Delaunay3D::Compute(const std::vector<glm::vec3>& points)
    {
        Delaunay3DResult result;
        const int numPoints = static_cast<int>(points.size());
        if (numPoints < 4) return result;

        // 1. Find 4 non-coplanar points for the initial tetrahedron
        int i0 = 0, i1 = -1, i2 = -1, i3 = -1;
        for (int i = 1; i < numPoints; ++i)
        {
            if (glm::length(points[i] - points[i0]) > 1e-5f) { i1 = i; break; }
        }
        if (i1 == -1) return result;

        for (int i = 1; i < numPoints; ++i)
        {
            if (i == i1) continue;
            if (glm::length(glm::cross(points[i1] - points[i0], points[i] - points[i0])) > 1e-5f)
            {
                i2 = i;
                break;
            }
        }
        if (i2 == -1) return result;

        for (int i = 1; i < numPoints; ++i)
        {
            if (i == i1 || i == i2) continue;
            if (std::abs(GeometryPredicates::Orient3D(points[i0], points[i1], points[i2], points[i])) > 1e-6)
            {
                i3 = i;
                break;
            }
        }
        if (i3 == -1) return result;

        std::vector<Tetrahedron> tetrahedra;
        tetrahedra.reserve(static_cast<size_t>(numPoints) * 6);
        tetrahedra.push_back(OrientPositively(points, Tetrahedron{ i0, i1, i2, i3, true, {} }));

        constexpr double kCoplanarEps = 1e-6;
        constexpr double kMin     = 1e-9;

        // 2. Insert remaining points one by one
        for (int pIdx = 0; pIdx < numPoints; ++pIdx)
        {
            if (pIdx == i0 || pIdx == i1 || pIdx == i2 || pIdx == i3)
                continue;

            const glm::vec3& p = points[pIdx];

            std::queue<FaceKey> faceQueue;
            std::queue<EdgeKey> edgeQueue;
            std::unordered_set<FaceKey> queuedFaces;
            std::unordered_set<EdgeKey> queuedEdges;

            auto enqueueFace = [&](const FaceKey& fk)
            {
                if (queuedFaces.insert(fk).second)
                    faceQueue.push(fk);
            };

            auto enqueueEdge = [&](const EdgeKey& ek)
            {
                if (queuedEdges.insert(ek).second)
                    edgeQueue.push(ek);
            };

            auto addAndEnqueueTet = [&](int a, int b, int c, int d)
            {
                Tetrahedron nt = OrientPositively(points, Tetrahedron{ a, b, c, d, true, {} });
                const double vol = std::abs(GeometryPredicates::Orient3D(
                    points[nt.a], points[nt.b], points[nt.c], points[nt.d]));
                if (!nt.circumsphere.bValid || vol <= kMin)
                    return;

                tetrahedra.push_back(nt);

                for (const TriangleFace& face : nt.GetFaces())
                    enqueueFace(FaceKey(face.a, face.b, face.c));

                const int v[4] = { nt.a, nt.b, nt.c, nt.d };
                for (int m = 0; m < 4; ++m)
                    for (int n = m + 1; n < 4; ++n)
                        enqueueEdge(EdgeKey(v[m], v[n]));
            };

            const int containingIdx = FindContainingTetrahedron(points, tetrahedra, p);

            if (containingIdx != -1)
            {
                // Copy by value
                const Tetrahedron containingTet = tetrahedra[containingIdx];
                // vertices of the current containing tetrahedron
                const int v[4] = { containingTet.a, containingTet.b, containingTet.c, containingTet.d };

                // Each face[k] is opposite vertex v[k]
                const TriangleFace oppFaces[4] = {
                    TriangleFace{ v[1], v[2], v[3], true },
                    TriangleFace{ v[0], v[2], v[3], true },
                    TriangleFace{ v[0], v[1], v[3], true },
                    TriangleFace{ v[0], v[1], v[2], true }
                };

                std::vector<int> coplanarFaceIndices;
                for (int k = 0; k < 4; ++k)
                {
                    const double side = GeometryPredicates::Orient3D(
                        points[oppFaces[k].a], points[oppFaces[k].b], points[oppFaces[k].c], p);
                    if (std::abs(side) <= kCoplanarEps)
                        coplanarFaceIndices.push_back(k);
                }

                if (coplanarFaceIndices.size() >= 3)
                {
                    // Point is coincident with an existing vertex
                    continue;
                }
                else if (coplanarFaceIndices.size() == 2)
                {
                    // Point lies on the edge shared by the two coplanar faces -> k-to-2k split
                    int edgeVerts[2] = { -1, -1 };
                    int evCount = 0;
                    
                    // oppFaces[k] is the face opposite to vertex v[k]
                    for (int k = 0; k < 4; ++k)
                    {
                        // the vertices making the edge are shared by the triangles opposite to k
                        // bc coplanarFaceIndices[i] contains the k (index) of the triangle that contains p
                        // since the triangle is the opposite of the vertex v[k] we take the v[k] for k that isn't coplanar
                        if (k != coplanarFaceIndices[0] && k != coplanarFaceIndices[1])
                            edgeVerts[evCount++] = v[k];
                    }

                    const int eu = edgeVerts[0];
                    const int ev = edgeVerts[1];

                    // get all tetrahedron sharing the edge (eu, ev)
                    std::vector<int> incidentTets;
                    for (int t = 0; t < static_cast<int>(tetrahedra.size()); ++t)
                    {
                        if (tetrahedra[t].bValid && tetrahedra[t].ContainsVertex(eu) && tetrahedra[t].ContainsVertex(ev))
                            incidentTets.push_back(t);
                    }

                    // Slice each tetrahedron in half at p: edge (eu, ev) becomes (eu, p) and (p, ev)
                    for (int tIdx : incidentTets)
                    {
                        const Tetrahedron oldTet = tetrahedra[tIdx];
                        tetrahedra[tIdx].bValid = false;

                        int x = -1, y = -1;
                        GeometryPredicates::GetOtherTwoVertices(oldTet, eu, ev, x, y);
                        addAndEnqueueTet(eu, pIdx, x, y);
                        addAndEnqueueTet(pIdx, ev, x, y);
                    }
                }
                else if (coplanarFaceIndices.size() == 1)
                {
                    // Point lies on the interior of one face -> 2-to-6 (inside) or 1-to-3 (outside) split
                    const TriangleFace& shared = oppFaces[coplanarFaceIndices[0]];
                    const FaceKey sharedKey(shared.a, shared.b, shared.c);

                    // Find the 1 or 2 tetrahedra sharing this face
                    std::vector<int> incidentTets;
                    for (int t = 0; t < static_cast<int>(tetrahedra.size()); ++t)
                    {
                        if (tetrahedra[t].bValid && GeometryPredicates::TetHasFace(tetrahedra[t], sharedKey))
                            incidentTets.push_back(t);
                    }

                    // Split the shared triangle into 3 sub-triangles around p and connect each to the opposite apex
                    for (int tIdx : incidentTets)
                    {
                        const Tetrahedron oldTet = tetrahedra[tIdx];
                        tetrahedra[tIdx].bValid = false;

                        const int opp = GeometryPredicates::GetOppositeVertex(oldTet, shared.a, shared.b, shared.c);
                        addAndEnqueueTet(shared.a, shared.b, opp, pIdx);
                        addAndEnqueueTet(shared.b, shared.c, opp, pIdx);
                        addAndEnqueueTet(shared.c, shared.a, opp, pIdx);
                    }
                }
                else
                {
                    // Point lies strictly inside containingTet -> 1-to-4 split
                    tetrahedra[containingIdx].bValid = false;
                    addAndEnqueueTet(pIdx, v[1], v[2], v[3]);
                    addAndEnqueueTet(v[0], pIdx, v[2], v[3]);
                    addAndEnqueueTet(v[0], v[1], pIdx, v[3]);
                    addAndEnqueueTet(v[0], v[1], v[2], pIdx);
                }
            }
            else
            {
                // Point lies outside the current convex hull -> connect to visible boundary faces
                const std::vector<TriangleFace> visibleFaces = FindVisibleBoundaryFaces(points, tetrahedra, p);
                for (const TriangleFace& face : visibleFaces)
                {
                    addAndEnqueueTet(face.a, face.b, face.c, pIdx);
                }
            }

            // 3. Restore Delaunay condition with tetrahedra flips
            std::vector<FaceKey> newFaces;
            std::vector<EdgeKey> newEdges;

            const int maxFlips = numPoints * 16;
            int flipCount = 0;

            while ((!faceQueue.empty() || !edgeQueue.empty()) && flipCount < maxFlips)
            {
                if (!faceQueue.empty())
                {
                    const FaceKey fk = faceQueue.front();
                    faceQueue.pop();
                    queuedFaces.erase(fk);

                    if (Try2To3Flip(points, tetrahedra, fk.a, fk.b, fk.c, newFaces, newEdges))
                    {
                        ++flipCount;
                        for (const FaceKey& nf : newFaces)
                        {
                            enqueueFace(nf);
                            enqueueEdge(EdgeKey(nf.a, nf.b));
                            enqueueEdge(EdgeKey(nf.b, nf.c));
                            enqueueEdge(EdgeKey(nf.c, nf.a));
                        }
                        for (const EdgeKey& ne : newEdges)
                            enqueueEdge(ne);
                    }
                }
                else
                {
                    const EdgeKey ek = edgeQueue.front();
                    edgeQueue.pop();
                    queuedEdges.erase(ek);

                    if (Try3To2Flip(points, tetrahedra, ek.u, ek.v, newFaces))
                    {
                        ++flipCount;
                        for (const FaceKey& nf : newFaces)
                        {
                            enqueueFace(nf);
                            enqueueEdge(EdgeKey(nf.a, nf.b));
                            enqueueEdge(EdgeKey(nf.b, nf.c));
                            enqueueEdge(EdgeKey(nf.c, nf.a));
                        }
                    }
                }
            }
        }

        // 4. Compact surviving valid tetrahedra into the output
        result.tetrahedra.reserve(tetrahedra.size());
        for (const Tetrahedron& tet : tetrahedra)
        {
            if (tet.bValid)
                result.tetrahedra.push_back(tet);
        }

        return result;
    }

    Tetrahedron Delaunay3D::OrientPositively(const std::vector<glm::vec3>& points, const Tetrahedron& tet)
    {
        Tetrahedron oriented = tet;
        const double vol = GeometryPredicates::Orient3D(
            points[oriented.a],
            points[oriented.b],
            points[oriented.c],
            points[oriented.d]);

        if (vol < 0.0)
        {
            std::swap(oriented.c, oriented.d);
        }

        oriented.circumsphere = GeometryPredicates::ComputeCircumsphere(
            points[oriented.a],
            points[oriented.b],
            points[oriented.c],
            points[oriented.d]);

        return oriented;
    }
    
    std::vector<TriangleFace> Delaunay3D::FindVisibleBoundaryFaces(
    const std::vector<glm::vec3>& points,
    const std::vector<Tetrahedron>& tetrahedra,
    const glm::vec3& p)
    {
        struct FaceOwner
        {
            TriangleFace face;
            int tetIndex = -1;
            int count = 0;
        };

        std::unordered_map<FaceKey, FaceOwner> faceMap;
        faceMap.reserve(tetrahedra.size() * 2);

        for (int tIdx = 0; tIdx < static_cast<int>(tetrahedra.size()); ++tIdx)
        {
            const Tetrahedron& tet = tetrahedra[tIdx];
            if (!tet.bValid) continue;

            for (const TriangleFace& face : tet.GetFaces())
            {
                FaceKey key(face.a, face.b, face.c);
                auto& entry = faceMap[key];
                // only get the face and tet index if this face isn't already connected to a tetrahedron
                if (entry.count == 0)
                {
                    entry.face = face;
                    entry.tetIndex = tIdx;
                }
                entry.count += 1;
            }
        }

        std::vector<TriangleFace> visibleFaces;
        constexpr double kPlaneEps = 1e-7;

        for (const auto& kv : faceMap)
        {
            const FaceOwner& entry = kv.second;

            // Only faces shared by a single tetrahedron lie on the outer hull boundary
            if (entry.count != 1) continue;

            const Tetrahedron& ownerTet = tetrahedra[entry.tetIndex];
            const int oppIdx = GeometryPredicates::GetOppositeVertex(
                ownerTet, entry.face.a, entry.face.b, entry.face.c);
            if (oppIdx < 0) continue;

            const glm::vec3& va = points[entry.face.a];
            const glm::vec3& vb = points[entry.face.b];
            const glm::vec3& vc = points[entry.face.c];

            // oppIdx is on the interior side of this boundary face; p is visible iff it lies
            // on the opposite side of plane (va, vb, vc) from oppIdx.
            const double oppSide = GeometryPredicates::Orient3D(va, vb, vc, points[oppIdx]);
            const double pSide   = GeometryPredicates::Orient3D(va, vb, vc, p);

            if (std::abs(oppSide) <= kPlaneEps || std::abs(pSide) <= kPlaneEps)
                continue;

            // to be visible, opposite point and added point need to be each one on a side
            if ((oppSide > 0.0 && pSide < 0.0) || (oppSide < 0.0 && pSide > 0.0))
            {
                visibleFaces.push_back(entry.face);
            }
        }

        return visibleFaces;
    }
    
    bool Delaunay3D::Needs3To2Flip(
        const std::vector<glm::vec3>& points,
        int d, int e,
        int a, int b, int c)
        {
            // 1. Segment (d, e) must pierce the strict interior of triangle (a, b, c)
            //    so the resulting 2 tetrahedra (a,b,c,d) and (a,b,c,e) are valid and non-overlapping.
            if (!GeometryPredicates::SegmentIntersectsTriangleInterior(
                    glm::dvec3(points[d]),
                    glm::dvec3(points[e]),
                    glm::dvec3(points[a]),
                    glm::dvec3(points[b]),
                    glm::dvec3(points[c])))
            {
                return false;
            }

            // 2. Build the two candidate tetrahedra sharing face (a, b, c)
            const Tetrahedron m1 = OrientPositively(points, Tetrahedron{ a, b, c, d, true, {} });
            const Tetrahedron m2 = OrientPositively(points, Tetrahedron{ a, b, c, e, true, {} });

            if (!m1.circumsphere.bValid || !m2.circumsphere.bValid)
                return false;

            // 3. Flip only if the new shared face (a, b, c) satisfies local Delaunay
            //    (neither opposite vertex lies inside the other's circumsphere).
            const bool eInsideM1 = GeometryPredicates::IsPointInCircumsphere(m1.circumsphere, points[e]);
            const bool dInsideM2 = GeometryPredicates::IsPointInCircumsphere(m2.circumsphere, points[d]);

            return !eInsideM1 && !dInsideM2;
        }
        
    int Delaunay3D::FindContainingTetrahedron(
        const std::vector<glm::vec3>& points,
        const std::vector<Tetrahedron>& tetrahedra,
        const glm::vec3& p)
    {
        for (int i = 0; i < static_cast<int>(tetrahedra.size()); ++i)
        {
            if (!tetrahedra[i].bValid) continue;
            if (GeometryPredicates::PointInOrOnTetrahedron(points, tetrahedra[i], p))
                return i;
        }
        return -1;
    }

    bool Delaunay3D::Try2To3Flip(
        const std::vector<glm::vec3>& points,
        std::vector<Tetrahedron>& tetrahedra,
        int f0, int f1, int f2,
        std::vector<FaceKey>& outNewFaces,
        std::vector<EdgeKey>& outNewEdges)
    {
        outNewFaces.clear();
        outNewEdges.clear();

        const FaceKey targetKey(f0, f1, f2);
        int tetIndices[2] = { -1, -1 };
        int oppVerts[2]   = { -1, -1 };
        int matchCount = 0;

        for (int i = 0; i < static_cast<int>(tetrahedra.size()); ++i)
        {
            const Tetrahedron& tet = tetrahedra[i];
            if (!tet.bValid) continue;
            if (GeometryPredicates::TetHasFace(tet, targetKey))
            {
                if (matchCount < 2)
                {
                    tetIndices[matchCount] = i;
                    oppVerts[matchCount] = GeometryPredicates::GetOppositeVertex(tet, f0, f1, f2);
                }
                ++matchCount;
            }
        }

        // A 2-to-3 flip only applies to an interior face shared by exactly 2 valid tetrahedra
        if (matchCount != 2)
            return false;

        const int idx1 = tetIndices[0];
        const int idx2 = tetIndices[1];
        const int d = oppVerts[0];
        const int e = oppVerts[1];

        if (d < 0 || e < 0 || d == e)
            return false;

        const Tetrahedron& t1 = tetrahedra[idx1];
        const Tetrahedron& t2 = tetrahedra[idx2];

        const bool eInT1 = GeometryPredicates::IsPointInCircumsphere(t1.circumsphere, points[e]);
        const bool dInT2 = GeometryPredicates::IsPointInCircumsphere(t2.circumsphere, points[d]);
        if (!eInT1 && !dInT2)
            return false;

        // Segment (d, e) must pierce the strict interior of triangle (f0, f1, f2)
        if (!GeometryPredicates::SegmentIntersectsTriangleInterior(
                glm::dvec3(points[d]),
                glm::dvec3(points[e]),
                glm::dvec3(points[f0]),
                glm::dvec3(points[f1]),
                glm::dvec3(points[f2])))
        {
            return false;
        }

        Tetrahedron n1 = OrientPositively(points, Tetrahedron{ d, e, f0, f1, true, {} });
        Tetrahedron n2 = OrientPositively(points, Tetrahedron{ d, e, f1, f2, true, {} });
        Tetrahedron n3 = OrientPositively(points, Tetrahedron{ d, e, f2, f0, true, {} });

        constexpr double kMin = 1e-9;
        if (std::abs(GeometryPredicates::Orient3D(points[n1.a], points[n1.b], points[n1.c], points[n1.d])) <= kMin ||
            std::abs(GeometryPredicates::Orient3D(points[n2.a], points[n2.b], points[n2.c], points[n2.d])) <= kMin ||
            std::abs(GeometryPredicates::Orient3D(points[n3.a], points[n3.b], points[n3.c], points[n3.d])) <= kMin)
        {
            return false;
        }

        tetrahedra[idx1].bValid = false;
        tetrahedra[idx2].bValid = false;

        tetrahedra.push_back(n1);
        tetrahedra.push_back(n2);
        tetrahedra.push_back(n3);

        outNewEdges.emplace_back(d, e);

        for (const Tetrahedron& nt : { n1, n2, n3 })
        {
            for (const TriangleFace& face : nt.GetFaces())
            {
                FaceKey fk(face.a, face.b, face.c);
                if (!(fk == targetKey))
                {
                    outNewFaces.push_back(fk);
                }
            }
        }

        return true;
    }

    bool Delaunay3D::Try3To2Flip(
        const std::vector<glm::vec3>& points,
        std::vector<Tetrahedron>& tetrahedra,
        int d, int e,
        std::vector<FaceKey>& outNewFaces)
    {
        outNewFaces.clear();
        if (d == e)
            return false;

        struct RingTet
        {
            int tetIndex = -1;
            int u = -1;
            int v = -1;
            double angle = 0.0;
        };

        std::vector<RingTet> ring;
        for (int i = 0; i < static_cast<int>(tetrahedra.size()); ++i)
        {
            const Tetrahedron& tet = tetrahedra[i];
            if (!tet.bValid) continue;
            if (tet.ContainsVertex(d) && tet.ContainsVertex(e))
            {
                int u = -1, v = -1;
                GeometryPredicates::GetOtherTwoVertices(tet, d, e, u, v);
                ring.push_back(RingTet{ i, u, v, 0.0 });
            }
        }

        // A 3-to-2 flip requires exactly 3 tetrahedra sharing edge (d, e)
        if (ring.size() != 3)
            return false;

        // Collect the 6 outer vertex indices from the 3 tetrahedra around edge (d, e)
        int outerVerts[6] = {
            ring[0].u, ring[0].v,
            ring[1].u, ring[1].v,
            ring[2].u, ring[2].v
        };
        std::sort(outerVerts, outerVerts + 6);

        // Closed 3-ring iff there are exactly 3 distinct outer vertices, each appearing twice: [a, a, b, b, c, c]
        const bool isClosed3Ring =
            (outerVerts[0] == outerVerts[1]) &&
            (outerVerts[2] == outerVerts[3]) &&
            (outerVerts[4] == outerVerts[5]) &&
            (outerVerts[1] != outerVerts[2]) &&
            (outerVerts[3] != outerVerts[4]);

        if (!isClosed3Ring)
            return false;

        const int a = outerVerts[0];
        const int b = outerVerts[2];
        const int c = outerVerts[4];

        if (!Needs3To2Flip(points, d, e, a, b, c))
            return false;

        Tetrahedron m1 = OrientPositively(points, Tetrahedron{ a, b, c, d, true, {} });
        Tetrahedron m2 = OrientPositively(points, Tetrahedron{ a, b, c, e, true, {} });

        constexpr double kMin = 1e-9;
        if (std::abs(GeometryPredicates::Orient3D(points[m1.a], points[m1.b], points[m1.c], points[m1.d])) <= kMin ||
            std::abs(GeometryPredicates::Orient3D(points[m2.a], points[m2.b], points[m2.c], points[m2.d])) <= kMin)
        {
            return false;
        }

        for (const RingTet& item : ring)
        {
            tetrahedra[item.tetIndex].bValid = false;
        }

        tetrahedra.push_back(m1);
        tetrahedra.push_back(m2);

        outNewFaces.emplace_back(a, b, c);
        for (const Tetrahedron& mt : { m1, m2 })
        {
            for (const TriangleFace& face : mt.GetFaces())
            {
                outNewFaces.emplace_back(face.a, face.b, face.c);
            }
        }

        return true;
    }
    
}
