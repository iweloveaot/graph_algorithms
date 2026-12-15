#include "vertex_queue_tests.h"
#include "graph_tests.h"
#include "coloring_tests.h"
#include "dijkstra_frontier_tests.h"
#include "shortest_paths_tests.h"

int main() {
    RUN_TEST(VertexQueue_DefaultCtor);
    RUN_TEST(VertexQueue_ReservePreservesEntries);
    RUN_TEST(VertexQueue_ReserveTooLarge);
    RUN_TEST(VertexQueue_PushSingle);
    RUN_TEST(VertexQueue_PopEmpty);
    RUN_TEST(VertexQueue_PopInInsertionOrder);
    RUN_TEST(VertexQueue_PushAfterDrain);
    RUN_TEST(VertexQueue_InterleavePushAndPop);
    RUN_TEST(VertexQueue_Clear);
    RUN_TEST(VertexQueue_MoveConstructionAfterPop);
    RUN_TEST(VertexQueue_MoveAssignmentReplacesEntries);
    RUN_TEST(VertexQueue_SelfMovePreservesEntries);

    RUN_TEST(Graph_Empty);
    RUN_TEST(Graph_AddVertex);
    RUN_TEST(Graph_VertexIdNotReused);
    RUN_TEST(Graph_RemoveInvalidVertex);
    RUN_TEST(Graph_RemoveIsolatedVertex);
    RUN_TEST(Graph_AddEdgeDefaultWeight);
    RUN_TEST(Graph_AddEdgeZeroWeight);
    RUN_TEST(Graph_AddEdgeMaximumWeight);
    RUN_TEST(Graph_StoresNegativeWeight);
    RUN_TEST(Graph_StoresWideWeight);
    RUN_TEST(Graph_RejectLoop);
    RUN_TEST(Graph_RejectMissingEndpoint);
    RUN_TEST(Graph_RejectDeletedEndpoint);
    RUN_TEST(Graph_ParallelEdges);
    RUN_TEST(Graph_ReadMissingEdge);
    RUN_TEST(Graph_ReadRemovedEdge);
    RUN_TEST(Graph_SetEdgeWeight);
    RUN_TEST(Graph_SetSameWeight);
    RUN_TEST(Graph_SetWeightOnMissingEdge);
    RUN_TEST(Graph_ChangesTextWeight);
    RUN_TEST(Graph_WeightNeedsNoDefaultConstructorOrAssignment);
    RUN_TEST(Graph_ReleasesWeightsAfterGrowingEdgeTable);
    RUN_TEST(Graph_ReleasesWeightWhenRemovingEdge);
    RUN_TEST(Graph_KeepsOldWeightWhenReplacementCopyFails);
    RUN_TEST(Graph_RemoveOnlyEdge);
    RUN_TEST(Graph_RemoveIncidentHead);
    RUN_TEST(Graph_RemoveIncidentMiddle);
    RUN_TEST(Graph_RemoveIncidentTail);
    RUN_TEST(Graph_RemoveEdgeTwice);
    RUN_TEST(Graph_RemoveEdgeWithUnknownId);
    RUN_TEST(Graph_EdgeIdNotReused);
    RUN_TEST(Graph_RemoveVertexCascades);
    RUN_TEST(Graph_TraverseVerticesById);
    RUN_TEST(Graph_TraverseEdgesById);
    RUN_TEST(Graph_TraverseIsolatedVertex);
    RUN_TEST(Graph_TraverseIncidentNeighborsAndWeights);
    RUN_TEST(Graph_TraverseMissingVertex);
    RUN_TEST(Graph_DistinctNeighborsInEncounterOrder);
    RUN_TEST(Graph_DistinctNeighborsForIsolatedVertex);
    RUN_TEST(Graph_DistinctNeighborsRejectWrongMarksSize);
    RUN_TEST(Graph_DistinctNeighborsRejectInvalidVertex);
    RUN_TEST(Graph_Swap);

    RUN_TEST(Coloring_FirstFitById_Empty);
    RUN_TEST(Coloring_FirstFitById_IsolatedVertices);
    RUN_TEST(Coloring_FirstFitById_Cycle);
    RUN_TEST(Coloring_FirstFitById_ParallelEdgesDoNotChangeColors);
    RUN_TEST(Coloring_FirstFitByDegree_Empty);
    RUN_TEST(Coloring_FirstFitByDegree_IsolatedVertices);
    RUN_TEST(Coloring_FirstFitByDegree_Cycle);
    RUN_TEST(Coloring_FirstFitByDegree_ParallelEdgesDoNotChangeColors);
    RUN_TEST(Coloring_Dsatur_Empty);
    RUN_TEST(Coloring_Dsatur_IsolatedVertices);
    RUN_TEST(Coloring_Dsatur_Cycle);
    RUN_TEST(Coloring_Dsatur_ParallelEdgesDoNotChangeColors);
    RUN_TEST(Coloring_RejectUnknownMethod);
    RUN_TEST(Coloring_DeletedVertexHasNoColor);
    RUN_TEST(Coloring_OutOfRangeVertexHasNoColor);
    RUN_TEST(Coloring_DisconnectedComponentsReuseColors);
    RUN_TEST(Coloring_DegreeOrderPicksCenterFirst);
    RUN_TEST(Coloring_DsaturCountsDistinctNeighborColors);
    RUN_TEST(Coloring_ResultOutlivesGraph);

    RUN_TEST(DijkstraFrontier_Empty);
    RUN_TEST(DijkstraFrontier_PopEmpty);
    RUN_TEST(DijkstraFrontier_PopMinimumDistance);
    RUN_TEST(DijkstraFrontier_EqualDistancesUseVertexId);
    RUN_TEST(DijkstraFrontier_ReplaceRemovesOldKey);
    RUN_TEST(DijkstraFrontier_ReplaceMissingKey);
    RUN_TEST(DijkstraFrontier_ReplaceRejectsDifferentVertex);
    RUN_TEST(DijkstraFrontier_ReplaceRejectsEqualPriority);
    RUN_TEST(DijkstraFrontier_ReplaceRejectsHigherPriorityValue);
    RUN_TEST(FrontierKey_Irreflexive);

    RUN_TEST(Bfs_RejectEmptyGraph);
    RUN_TEST(Bfs_IgnoresFractionalWeights);
    RUN_TEST(Coloring_IgnoresTextWeights);
    RUN_TEST(Dijkstra_RejectsNegativeWeight);
    RUN_TEST(Dijkstra_RejectsUnrepresentableDistance);
    RUN_TEST(Dijkstra_IgnoresTooLargeDetourWhenShorterPathExists);
    RUN_TEST(Bfs_RejectMissingSource);
    RUN_TEST(Bfs_RejectDeletedSource);
    RUN_TEST(Bfs_SelfPath);
    RUN_TEST(Bfs_UnreachableTarget);
    RUN_TEST(Bfs_RejectInvalidTarget);
    RUN_TEST(Bfs_RejectDeletedTarget);
    RUN_TEST(Bfs_ParallelEdges);
    RUN_TEST(Bfs_WeightedTriangle);
    RUN_TEST(Bfs_EqualParallelCostKeepsFirstEdge);
    RUN_TEST(Dijkstra_RejectEmptyGraph);
    RUN_TEST(Dijkstra_RejectMissingSource);
    RUN_TEST(Dijkstra_RejectDeletedSource);
    RUN_TEST(Dijkstra_SelfPath);
    RUN_TEST(Dijkstra_UnreachableTarget);
    RUN_TEST(Dijkstra_RejectInvalidTarget);
    RUN_TEST(Dijkstra_RejectDeletedTarget);
    RUN_TEST(Dijkstra_ParallelEdges);
    RUN_TEST(Dijkstra_WeightedTriangle);
    RUN_TEST(Dijkstra_EqualParallelCostKeepsFirstEdge);
    RUN_TEST(Dijkstra_ZeroWeightCycle);
    RUN_TEST(Dijkstra_LargeDistance);
    RUN_TEST(Dijkstra_EqualDistanceExpandsLowerVertexId);
    RUN_TEST(ShortestPaths_AlgorithmsAgreeForUnitWeights);
    RUN_TEST(ShortestPaths_RecomputeAfterWeightChange);
    RUN_TEST(ShortestPaths_SnapshotKeepsOriginalActiveVertices);
    RUN_TEST(ShortestPaths_ResultOutlivesGraph);
    RUN_TEST(Dijkstra_RepeatRunKeepsSameRoute);

    print_test_results();
    if (graph_tests_failed != 0) {
        return 1;
    }
    return 0;
}
