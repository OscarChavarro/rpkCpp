// Copyright (c) 2009-2013 INRIA Sophia-Antipolis (France),
//               2014-2015 GeometryFactory (France).
// All rights reserved.
//
// This file is part of CGAL (www.cgal.org).
//
// $URL$
// $Id$
// SPDX-License-Identifier: GPL-3.0-or-later OR LicenseRef-Commercial
//
// Author(s) : Jane Tournois, Raul Gallegos, Pierre Alliez, Stéphane Tayeb
//

// References:
// [LLOY1982] Lloyd, S. P. "Least Squares Quantization in PCM". IEEE
//     Transactions on Information Theory 28(2), 1982, pp. 129-137.
// [DU1999] Du, Q., Faber, V. and Gunzburger, M. "Centroidal Voronoi
//     Tessellations: Applications and Algorithms". SIAM Review 41(4), 1999,
//     pp. 637-676.
// [TOUR2010b] Tournois, J., Alliez, P. and Devillers, O. "2D Centroidal Voronoi
//     Tessellations with Constraints". Numerical Mathematics: Theory, Methods
//     and Applications 3(2), 2010, pp. 212-222.

#ifndef CGAL_LLOYD_ITERATION_H
#define CGAL_LLOYD_ITERATION_H

#include <cfloat>

#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"
#include "java/util/TreeSet.txx"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/_PlanarPointKey.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/centroidalVoronoi/_BoundedVoronoiDiagram.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/delaunayRefinement/_DelaunayMeshSizeCriteria2.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/delaunayRefinement/_DelaunayTerminator.h"

/**
 * Iterative optimizer of the positions of the vertices of a mesh. With `_CentroidRelocation` as its
 * `MoveFunction`, it is Lloyd's method as described in section [DU1999].5.2, applied to a
 * triangulation with constraints as described in section [TOUR2010b].3.
 *
 * Correspondence with [DU1999].5.2:
 * - step 0, the initial points: the vertices of the mesh that is received.
 * - step 1, the Voronoi tessellation: `updateMesh`, that updates its dual, and
 *   `updateBlindFaces`. The cells are built one by one, when they are needed.
 * - step 2, the centroids are the new points: `computeMoves`.
 * - step 3, the convergence criterion: `checkConvergence`.
 *
 * It is the "Method I" of section [LLOY1982].VI, that is defined in one dimension and alternates
 * two conditions: the generators are the centroids of their cells (section [LLOY1982].IV), and the
 * cells have the points that are closer to their generator than to the others (section
 * [LLOY1982].V), that is, they are the ones of the Voronoi diagram. Neither of the two steps
 * increases the energy, but its limit may be a local minimum, or even a saddle point, instead of
 * the absolute minimum (section [LLOY1982].VI, with examples in appendix B of the article).
 */
template <typename CDT,
          typename MoveFunction>
class _LloydIteration
{
  // Types
  typedef CDT  Tr;

  typedef typename Tr::Point            Point2;
  typedef typename Tr::FaceHandle      FaceHandle;
  typedef typename Tr::VertexHandle    VertexHandle;
  typedef typename Tr::FaceCirculator  FaceCirculator;

  struct Move {
    VertexHandle vertex;
    Point2 position;
  };

  typedef java::ArrayList<VertexHandle>  VertexList;
  typedef java::ArrayList<Move>          MoveList;

  typedef typename MoveFunction::SizingField SizingField;

public:
  /**
   * Constructor
   */
  _LloydIteration(CDT& cdt,
                  const double& convergenceRatio = 0., //no criterion
                  const double& freezeRatio = 0., //no criterion
                  const MoveFunction moveFunction = MoveFunction())
    : cdt(cdt)
    , squaredFreezeRatio(freezeRatio * freezeRatio)
    , convergenceRatio(convergenceRatio)
    , moveFunction(moveFunction)
    , sizingField(cdt)
    , seeds()
    , seedsMark(false)
    , frozenPoints()
  {
  }

  /// The components that contain a seed are marked with `mark`.
  void setSeeds(const java::ArrayList<Point2>& seeds, const bool mark = false)
  {
    this->seeds = seeds;
    seedsMark = mark;
  }

  /** The vertices at these positions do not move. It is not in CGAL. */
  void setFrozenPoints(const java::ArrayList<Point2>& points)
  {
    frozenPoints.clear();
    for(long i = 0; i < points.size(); ++i)
      frozenPoints.add(_PlanarPointKey{points.get(i).x, points.get(i).y});
  }

  /**
   * Alternates the relocation of all the vertices to the centroids of their cells and the update
   * of the triangulation, as described in sections [DU1999].5.2 and [TOUR2010b].3. The vertices
   * with incident constraints do not move.
   *
   * There are three stop criteria besides the number of iterations. `checkConvergence` is an
   * adaptation of the one of section [TOUR2010b].3. The other two are not in the articles, and
   * depend on the vertices that are frozen because they hardly move: the process stops when there
   * is not any vertex left to move, or when the ones left are less than 1% and their number does
   * not change.
   */
  void operator()(const long numberOfIterations)
  {
    // Fill list containing moving vertices
    VertexList movingVertices;
    for(typename Tr::FiniteVerticesIterator
      vit = cdt.finiteVerticesBegin();
      vit != cdt.finiteVerticesEnd();
      ++vit )
    {
      if(!cdt.areThereIncidentConstraints(vit) &&
         !frozenPoints.contains(_PlanarPointKey{vit->point().x, vit->point().y}))
        movingVertices.add(vit);
    }

  double initialNumberOfVertices = static_cast<double>(movingVertices.size());

    // Initialize big moves (stores the largest moves)
    bigMoves.clear();
    const long bigMovesSize = java::Math::max(1L, movingVertices.size()/100);
    for(long i = 0; i < bigMovesSize; ++i)
      bigMoves.add(0.0);

    long numberOfMovedVertices = -1;

    // Iterate
    for(long i = 0; i < numberOfIterations; ++i)
    {
      this->beforeMove();

      // Compute move for each vertex
      MoveList moves = computeMoves(movingVertices);

      //Pb with Freeze : sometimes a few vertices continue moving indefinitely
      //if the nb of moving vertices is < 2% of total nb AND does not decrease
      if(squaredFreezeRatio > 0.
        && numberOfMovedVertices >= 0
        && numberOfMovedVertices < 0.01 * initialNumberOfVertices
        && numberOfMovedVertices == movingVertices.size())
      {
        // we should stop because we are
        // probably entering an infinite instable loop
        break;
      }

      if ( checkConvergence() )
        break;

      // Update mesh with those moves
      updateMesh(moves);
      numberOfMovedVertices = movingVertices.size();

      this->afterMove();
    }

    this->afterAllMoves();
  }

private:
  /**
   * Returns moves for vertices of list `movingVertices`.
   */
  MoveList computeMoves(VertexList& movingVertices)
  {
    // Store new location of points which have to move
    MoveList moves;
    moves.ensureCapacity(movingVertices.size());

    // reset worst_move list
    for(long i = 0; i < bigMoves.size(); ++i)
      bigMoves.set(i, 0.0);

    // Get move for each moving vertex
    VertexList stillMoving;
    for(long i = 0; i < movingVertices.size(); ++i)
    {
      VertexHandle oldv = movingVertices.get(i);
      Vector2Dd move = computeMove(oldv);

      if ( ! move.equals(Vector2Dd()) )
      {
        moves.add(Move{oldv, oldv->point().add(move)});
        stillMoving.add(oldv);
      }
      else if(!(squaredFreezeRatio > 0.)) //freezing OFF
        stillMoving.add(oldv);
    }
    movingVertices = stillMoving;
    return moves;
  }

  /**
   * Returns the move for vertex `v`.
   *
   * `squaredMoveRatio` is the square of the move ratio mr(x) = |x - x*| / diameter(V) from
   * section [TOUR2010b].3, but relative to the smallest circumradius of the incident faces, that
   * is cheaper to find than the diameter of the cell V. A vertex with a ratio under the freeze
   * bound is not moved any more, which is not in the article.
   */
  Vector2Dd computeMove(const VertexHandle& v)
  {
    // Get move from move function
    Vector2Dd move = moveFunction(v, cdt, sizingField);

    double squaredLocalSize = minimumSquaredCircumradius(v);
    if ( 0 == squaredLocalSize )
      return Vector2Dd();

    double squaredMoveRatio = move.lengthSquared() / squaredLocalSize;

    // Move point only if displacement is big enough w.r.t. local size
    if ( squaredMoveRatio < squaredFreezeRatio )
      return Vector2Dd();

    // Update big moves
    updateBigMoves(squaredMoveRatio);

    return move;
  }

  /**
   * Returns the minimum cicumradius length of faces incident to `v`.
   */
  double minimumSquaredCircumradius(const VertexHandle& v) const
  {
    FaceCirculator face = cdt.incidentFaces(v);
    FaceCirculator end = face;

    // Get first face sq_circumradius_length
    // Initialize min
    double minimumSquaredRadius = DBL_MAX;
    // Find the minimum value
    do
    {
      if (!cdt.isInfinite(face))
      {
        const double sqr = squaredCircumradius(face);
        if (sqr < minimumSquaredRadius)
          minimumSquaredRadius = sqr;
      }
      face++;
    }
    while(face != end);

    return minimumSquaredRadius;
  }

  double squaredCircumradius(const FaceHandle& f) const
  {
    Point2 cc = cdt.circumcenter(f);
    Point2 p0 = f->vertex(0)->point();
    return cc.subtract(p0).lengthSquared();
  }

  /**
   * update bigMoves list, from the largest to the smallest, with newSquaredMoveRatio value
   */
  void updateBigMoves(const double& newSquaredMoveRatio)
  {
    const long last = bigMoves.size() - 1;
    if ( newSquaredMoveRatio > bigMoves.get(last) )
    {
      // Remove last value
      bigMoves.remove(last);

      // Insert value at the right place
      long position = 0;
      while ( position < last && !(bigMoves.get(position) < newSquaredMoveRatio) )
        ++position;

      bigMoves.add(position, newSquaredMoveRatio);
    }
  }

  /**
   * Convergence criterion. The one of section [TOUR2010b].3 stops when the largest move ratio of
   * all the generators is less than p, with a typical value of 1%. Here it is the mean of the 1%
   * of the moves with the largest ratios that has to be less than `convergenceRatio`.
   */
  bool checkConvergence() const
  {
    double sum = 0;
    for(long i = 0; i < bigMoves.size(); ++i)
      sum += java::Math::sqrt(bigMoves.get(i));

    return ( sum/static_cast<double>(bigMoves.size()) < convergenceRatio );
  }

  /**
   * Updates the triangulation after the relocation of its vertices. Each vertex is removed, and
   * inserted again in its new position.
   */
  void updateMesh(const MoveList& moves)
  {
    // Apply moves in triangulation
    for(long i = 0; i < moves.size(); ++i)
    {
      const VertexHandle v = moves.get(i).vertex;
      const Point2& newPosition = moves.get(i).position;
      const double size = v->getSizingInfo();

      //cdt.move(v, newPosition);
      //function not available, see _ConstrainedTriangulation2
      cdt.remove(v);
      VertexHandle newV = cdt.insert(newPosition);

      newV->setSizingInfo(size);
    }
  }

  void beforeMove()
  {
    updateBlindFaces();
  }

  void afterMove()
  {
    //update inside/outside tags
    typedef _DelaunayMeshSizeCriteria2<CDT> Criteria;
    _DelaunayTerminator<CDT, Criteria>::markFacets(cdt,
      seeds,
      seedsMark/*faces that are not in domain are tagged false*/);
  }

  void afterAllMoves()
  {
    updateBlindFaces();
  }

  /** Algorithm [TOUR2010b].1, that has to be repeated each time that the triangulation changes. */
  void updateBlindFaces()
  {
    _BoundedVoronoiDiagram<CDT> cvd(cdt);
    cvd.tagFacesBlind();
  }

private:
  // -----------------------------------
  // Private data
  // -----------------------------------
  CDT& cdt;
  double squaredFreezeRatio;
  double convergenceRatio;
  MoveFunction moveFunction;
  SizingField sizingField;
  java::ArrayList<Point2> seeds;
  bool seedsMark;
  java::TreeSet<_PlanarPointKey> frozenPoints;

  java::ArrayList<double> bigMoves;
};

#endif // CGAL_LLOYD_ITERATION_H
