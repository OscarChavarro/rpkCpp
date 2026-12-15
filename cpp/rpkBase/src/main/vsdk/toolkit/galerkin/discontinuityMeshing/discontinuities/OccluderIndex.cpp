#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/elements/RpkVertex.h"
#include "vsdk/toolkit/galerkin/discontinuityMeshing/discontinuities/OccluderIndex.h"

OccluderIndex::OccluderIndex(const java::ArrayList<PatchMesh *> *meshes):
    patchBoxes(),
    nodeBoxes(),
    nodeLinks(),
    items()
{
    for ( long m = 0; m < meshes->size(); m++ ) {
        const Patch *patch = meshes->get(m)->getPatch();
        double box[6];
        for ( int i = 0; i < patch->getNumberOfVertices(); i++ ) {
            const Vector3Dd &p = *patch->getVertices()[i]->point;
            for ( int k = 0; k < 3; k++ ) {
                const double c = p.component(k);
                box[k] = i == 0 || c < box[k] ? c : box[k];
                box[3 + k] = i == 0 || c > box[3 + k] ? c : box[3 + k];
            }
        }
        for ( int k = 0; k < 6; k++ ) {
            patchBoxes.add(box[k]);
        }
        items.add(static_cast<int>(m));
    }
    if ( items.size() > 0 ) {
        buildNode(0, static_cast<int>(items.size()));
    }
}

/**
The node over items [first, first + count): split at the mean of the box
centres along the longest axis of their extent; in halves by position when
every centre falls on one side. Returns its index
*/
int
OccluderIndex::buildNode(int first, int count) {
    const int node = static_cast<int>(nodeLinks.size() / 4);
    double box[6];
    double centreLow[3];
    double centreHigh[3];
    for ( int i = 0; i < count; i++ ) {
        const int item = items.get(first + i);
        for ( int k = 0; k < 3; k++ ) {
            const double lo = patchBoxes.get(6 * item + k);
            const double hi = patchBoxes.get(6 * item + 3 + k);
            const double centre = 0.5 * (lo + hi);
            box[k] = i == 0 || lo < box[k] ? lo : box[k];
            box[3 + k] = i == 0 || hi > box[3 + k] ? hi : box[3 + k];
            centreLow[k] = i == 0 || centre < centreLow[k] ? centre : centreLow[k];
            centreHigh[k] = i == 0 || centre > centreHigh[k] ? centre : centreHigh[k];
        }
    }
    for ( int k = 0; k < 6; k++ ) {
        nodeBoxes.add(box[k]);
    }
    nodeLinks.add(first);
    nodeLinks.add(count);
    nodeLinks.add(-1);
    nodeLinks.add(-1);
    if ( count <= LEAF_SIZE ) {
        return node;
    }
    int axis = 0;
    for ( int k = 1; k < 3; k++ ) {
        if ( centreHigh[k] - centreLow[k] > centreHigh[axis] - centreLow[axis] ) {
            axis = k;
        }
    }
    double mean = 0.0;
    for ( int i = 0; i < count; i++ ) {
        const int item = items.get(first + i);
        mean += 0.5 * (patchBoxes.get(6 * item + axis) + patchBoxes.get(6 * item + 3 + axis));
    }
    mean /= count;
    // Stable partition: the order inside each side is kept
    java::ArrayList<int> low;
    java::ArrayList<int> high;
    for ( int i = 0; i < count; i++ ) {
        const int item = items.get(first + i);
        const double centre = 0.5 * (patchBoxes.get(6 * item + axis) + patchBoxes.get(6 * item + 3 + axis));
        if ( centre < mean ) {
            low.add(item);
        } else {
            high.add(item);
        }
    }
    int lowCount = static_cast<int>(low.size());
    if ( lowCount == 0 || lowCount == count ) {
        lowCount = count / 2;
    } else {
        for ( int i = 0; i < lowCount; i++ ) {
            items.set(first + i, low.get(i));
        }
        for ( long i = 0; i < high.size(); i++ ) {
            items.set(first + lowCount + static_cast<int>(i), high.get(i));
        }
    }
    const int left = buildNode(first, lowCount);
    const int right = buildNode(first + lowCount, count - lowCount);
    nodeLinks.set(4 * node + 2, left);
    nodeLinks.set(4 * node + 3, right);
    return node;
}

bool
OccluderIndex::overlaps(const double *box, const Vector3Dd &minimum, const Vector3Dd &maximum, double margin) {
    for ( int k = 0; k < 3; k++ ) {
        if ( box[3 + k] < minimum.component(k) - margin || box[k] > maximum.component(k) + margin ) {
            return false;
        }
    }
    return true;
}

/**
Bottom-up merge sort of the values
*/
void
OccluderIndex::sortAscending(java::ArrayList<int> *values, java::ArrayList<int> *buffer) {
    const long n = values->size();
    buffer->clear();
    for ( long i = 0; i < n; i++ ) {
        buffer->add(values->get(i));
    }
    java::ArrayList<int> *from = values;
    java::ArrayList<int> *to = buffer;
    for ( long width = 1; width < n; width *= 2 ) {
        for ( long low = 0; low < n; low += 2 * width ) {
            const long middle = low + width < n ? low + width : n;
            const long high = low + 2 * width < n ? low + 2 * width : n;
            long i = low;
            long j = middle;
            for ( long k = low; k < high; k++ ) {
                if ( i < middle && (j >= high || from->get(i) <= from->get(j)) ) {
                    to->set(k, from->get(i++));
                } else {
                    to->set(k, from->get(j++));
                }
            }
        }
        java::ArrayList<int> *swap = from;
        from = to;
        to = swap;
    }
    if ( from != values ) {
        for ( long i = 0; i < n; i++ ) {
            values->set(i, from->get(i));
        }
    }
}

void
OccluderIndex::query(
    const Vector3Dd &minimum,
    const Vector3Dd &maximum,
    double margin,
    java::ArrayList<int> *result,
    java::ArrayList<int> *buffer) const
{
    result->clear();
    if ( nodeLinks.size() == 0 ) {
        return;
    }
    // Depth-first, with the buffer as the stack
    buffer->clear();
    buffer->add(0);
    double box[6];
    while ( buffer->size() > 0 ) {
        const int node = buffer->get(buffer->size() - 1);
        buffer->remove(buffer->size() - 1);
        for ( int k = 0; k < 6; k++ ) {
            box[k] = nodeBoxes.get(6 * node + k);
        }
        if ( !overlaps(box, minimum, maximum, margin) ) {
            continue;
        }
        const int left = nodeLinks.get(4 * node + 2);
        if ( left >= 0 ) {
            buffer->add(nodeLinks.get(4 * node + 3));
            buffer->add(left);
            continue;
        }
        const int first = nodeLinks.get(4 * node);
        const int count = nodeLinks.get(4 * node + 1);
        for ( int i = 0; i < count; i++ ) {
            const int item = items.get(first + i);
            for ( int k = 0; k < 6; k++ ) {
                box[k] = patchBoxes.get(6 * item + k);
            }
            if ( overlaps(box, minimum, maximum, margin) ) {
                result->add(item);
            }
        }
    }
    sortAscending(result, buffer);
}
