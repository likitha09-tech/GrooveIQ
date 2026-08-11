/*
 * ================================================================
 *   AR DANCE MOVE TRACKER — Single File C Program
 *
 *   WHAT THIS PROGRAM DOES:
 *   - Simulates two dancers (Alice and Bob) performing dance moves
 *   - Compares their moves with a reference/expert dance sequence
 *   - Shows % similarity for each dancer vs the reference
 *   - Shows a bar chart of how well each frame matched
 *   - Demonstrates every data structure from the syllabus
 * ================================================================
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <time.h>

/* ---------------------------------------------------------------
 *  CONSTANTS
 * --------------------------------------------------------------- */
#define MAX_JOINTS     17    /* body keypoints (nose, shoulders, etc.) */
#define MAX_NAME       50
#define STACK_SIZE     100
#define QUEUE_SIZE     100
#define HASH_SIZE      31
#define MAX_FRAMES     50

/* ---------------------------------------------------------------
 *  BASIC TYPES
 *  Joint  = one body point (x, y coordinates on screen)
 *  Frame  = one snapshot of the dancer's full body pose
 * --------------------------------------------------------------- */
typedef struct {
    float x;    /* horizontal position, 0.0 to 1.0 */
    float y;    /* vertical   position, 0.0 to 1.0 */
} Joint;

typedef struct {
    int   id;
    float timestamp;
    Joint joints[MAX_JOINTS]; /* all 17 body keypoints */
    char  label[MAX_NAME];    /* e.g. "arms_up", "squat" */
} Frame;


/* ================================================================
 *  UNIT I — STACK
 *  Used for: storing undo history of dance frames
 *  A stack works like a stack of plates — last in, first out.
 * ================================================================ */
typedef struct {
    Frame data[STACK_SIZE];
    int   top;  /* index of the top element; -1 means empty */
} Stack;

void stack_init(Stack *s) {
    s->top = -1;
}

/* Push = add a frame on top */
int stack_push(Stack *s, Frame f) {
    if (s->top >= STACK_SIZE - 1) {
        printf("[Stack] Full! Cannot push.\n");
        return 0;
    }
    s->data[++(s->top)] = f;
    return 1;
}

/* Pop = remove and return the top frame */
int stack_pop(Stack *s, Frame *out) {
    if (s->top == -1) {
        printf("[Stack] Empty! Nothing to pop.\n");
        return 0;
    }
    *out = s->data[(s->top)--];
    return 1;
}

int stack_is_empty(Stack *s) { return s->top == -1; }

void stack_print(Stack *s) {
    printf("  Stack (top→bottom): ");
    for (int i = s->top; i >= 0; i--)
        printf("[Frame#%d] ", s->data[i].id);
    printf("\n");
}


/* ================================================================
 *  UNIT II — CIRCULAR QUEUE
 *  Used for: live streaming frames from the camera
 *  Works like a circular conveyor belt — when it fills up,
 *  the oldest frame is replaced by the newest one.
 * ================================================================ */
typedef struct {
    Frame data[QUEUE_SIZE];
    int   front, rear, size;
} CircularQueue;

void cq_init(CircularQueue *q) {
    q->front = q->rear = 0;
    q->size  = 0;
}

void cq_enqueue(CircularQueue *q, Frame f) {
    if (q->size == QUEUE_SIZE) {
        /* Queue full: overwrite oldest (ring behaviour) */
        q->front = (q->front + 1) % QUEUE_SIZE;
        q->size--;
    }
    q->data[q->rear] = f;
    q->rear = (q->rear + 1) % QUEUE_SIZE;
    q->size++;
}

int cq_dequeue(CircularQueue *q, Frame *out) {
    if (q->size == 0) return 0;
    *out    = q->data[q->front];
    q->front = (q->front + 1) % QUEUE_SIZE;
    q->size--;
    return 1;
}

void cq_print(CircularQueue *q) {
    printf("  Circular Queue (%d frames): ", q->size);
    for (int i = 0; i < q->size; i++)
        printf("[Frame#%d] ", q->data[(q->front + i) % QUEUE_SIZE].id);
    printf("\n");
}


/* ================================================================
 *  UNIT II — SINGLY LINKED LIST
 *  Used for: storing the raw list of captured frames
 *  Each node points to the next one, like a chain.
 * ================================================================ */
typedef struct SNode {
    Frame        frame;
    struct SNode *next;
} SNode;

typedef struct {
    SNode *head;
    int    size;
} LinkedList;

void ll_init(LinkedList *l) { l->head = NULL; l->size = 0; }

void ll_insert(LinkedList *l, Frame f) {
    SNode *n = (SNode *)malloc(sizeof(SNode));
    n->frame = f;
    n->next  = NULL;
    if (!l->head) { l->head = n; }
    else {
        SNode *cur = l->head;
        while (cur->next) cur = cur->next;
        cur->next = n;
    }
    l->size++;
}

void ll_delete(LinkedList *l, int frame_id) {
    SNode *cur = l->head, *prev = NULL;
    while (cur) {
        if (cur->frame.id == frame_id) {
            if (prev) prev->next = cur->next;
            else      l->head   = cur->next;
            free(cur); l->size--;
            printf("  [LinkedList] Deleted Frame#%d\n", frame_id);
            return;
        }
        prev = cur; cur = cur->next;
    }
}

void ll_print(LinkedList *l) {
    printf("  Linked List (%d frames): HEAD", l->size);
    SNode *cur = l->head;
    while (cur) { printf(" -> Frame#%d", cur->frame.id); cur = cur->next; }
    printf(" -> NULL\n");
}

void ll_free(LinkedList *l) {
    SNode *cur = l->head, *tmp;
    while (cur) { tmp = cur->next; free(cur); cur = tmp; }
    l->head = NULL; l->size = 0;
}


/* ================================================================
 *  UNIT III — DOUBLY LINKED LIST
 *  Used for: storing the full dance session (can go forward/back)
 *  Each node points to BOTH the next and the previous node.
 * ================================================================ */
typedef struct DNode {
    Frame        frame;
    struct DNode *prev;
    struct DNode *next;
} DNode;

typedef struct {
    DNode *head;
    DNode *tail;
    int    size;
} DLinkedList;

void dll_init(DLinkedList *l) { l->head = l->tail = NULL; l->size = 0; }

void dll_insert(DLinkedList *l, Frame f) {
    DNode *n = (DNode *)malloc(sizeof(DNode));
    n->frame = f; n->next = NULL; n->prev = l->tail;
    if (l->tail) l->tail->next = n; else l->head = n;
    l->tail = n; l->size++;
}

void dll_print_forward(DLinkedList *l) {
    printf("  DLL forward (%d frames): ", l->size);
    DNode *cur = l->head;
    while (cur) { printf("[Frame#%d]", cur->frame.id); if(cur->next) printf(" <-> "); cur = cur->next; }
    printf("\n");
}

void dll_print_backward(DLinkedList *l) {
    printf("  DLL backward: ");
    DNode *cur = l->tail;
    while (cur) { printf("[Frame#%d]", cur->frame.id); if(cur->prev) printf(" <-> "); cur = cur->prev; }
    printf("\n");
}

void dll_free(DLinkedList *l) {
    DNode *cur = l->head, *tmp;
    while (cur) { tmp = cur->next; free(cur); cur = tmp; }
    l->head = l->tail = NULL; l->size = 0;
}


/* ================================================================
 *  UNIT III — SORTING (Merge Sort)
 *  Used for: sorting frames by their ID before comparison
 *  Merge Sort splits the list in half, sorts each half,
 *  then merges them back together. Time: O(n log n).
 * ================================================================ */
static void merge(Frame *arr, int l, int m, int r) {
    int n1 = m-l+1, n2 = r-m;
    Frame *L = malloc(n1 * sizeof(Frame));
    Frame *R = malloc(n2 * sizeof(Frame));
    for (int i=0;i<n1;i++) L[i]=arr[l+i];
    for (int j=0;j<n2;j++) R[j]=arr[m+1+j];
    int i=0,j=0,k=l;
    while (i<n1 && j<n2) {
        if (L[i].id <= R[j].id) arr[k++]=L[i++];
        else                    arr[k++]=R[j++];
    }
    while (i<n1) arr[k++]=L[i++];
    while (j<n2) arr[k++]=R[j++];
    free(L); free(R);
}

void merge_sort(Frame *arr, int l, int r) {
    if (l < r) {
        int m = l + (r-l)/2;
        merge_sort(arr, l, m);
        merge_sort(arr, m+1, r);
        merge(arr, l, m, r);
    }
}


/* ================================================================
 *  UNIT IV — BINARY SEARCH TREE (BST)
 *  Used for: indexing similarity scores for quick lookup
 *  Left child < parent < right child. Search is O(log n).
 * ================================================================ */
typedef struct BSTNode {
    float           score;
    int             frame_id;
    char            label[MAX_NAME];
    struct BSTNode *left, *right;
} BSTNode;

BSTNode *bst_insert(BSTNode *root, float score, int fid, const char *label) {
    if (!root) {
        BSTNode *n = calloc(1, sizeof(BSTNode));
        n->score = score; n->frame_id = fid;
        strncpy(n->label, label, MAX_NAME-1);
        return n;
    }
    if (score < root->score) root->left  = bst_insert(root->left,  score, fid, label);
    else                     root->right = bst_insert(root->right, score, fid, label);
    return root;
}

/* In-order traversal prints scores from lowest to highest */
void bst_inorder(BSTNode *root) {
    if (!root) return;
    bst_inorder(root->left);
    printf("    Score:%.1f%% -> Frame#%d [%s]\n",
           root->score*100, root->frame_id, root->label);
    bst_inorder(root->right);
}

void bst_free(BSTNode *root) {
    if (!root) return;
    bst_free(root->left); bst_free(root->right); free(root);
}


/* ================================================================
 *  UNIT IV — MIN-HEAP / PRIORITY QUEUE
 *  Used for: finding the worst-matching frames to improve
 *  The frame with the LOWEST similarity always comes out first.
 * ================================================================ */
typedef struct { float score; int frame_id; char label[MAX_NAME]; } HeapItem;

typedef struct {
    HeapItem data[MAX_FRAMES];
    int      size;
} MinHeap;

void heap_init(MinHeap *h) { h->size = 0; }

void heap_push(MinHeap *h, float score, int fid, const char *lbl) {
    if (h->size >= MAX_FRAMES) return;
    int i = h->size++;
    h->data[i].score = score; h->data[i].frame_id = fid;
    strncpy(h->data[i].label, lbl, MAX_NAME-1);
    /* bubble up */
    while (i > 0) {
        int parent = (i-1)/2;
        if (h->data[parent].score > h->data[i].score) {
            HeapItem tmp = h->data[parent];
            h->data[parent] = h->data[i];
            h->data[i] = tmp;
            i = parent;
        } else break;
    }
}

HeapItem heap_pop(MinHeap *h) {
    HeapItem result = h->data[0];
    h->data[0] = h->data[--h->size];
    /* sift down */
    int i = 0;
    while (1) {
        int l=2*i+1, r=2*i+2, smallest=i;
        if (l<h->size && h->data[l].score < h->data[smallest].score) smallest=l;
        if (r<h->size && h->data[r].score < h->data[smallest].score) smallest=r;
        if (smallest == i) break;
        HeapItem tmp = h->data[i]; h->data[i]=h->data[smallest]; h->data[smallest]=tmp;
        i = smallest;
    }
    return result;
}


/* ================================================================
 *  UNIT V — HASH TABLE
 *  Used for: a dictionary of dance move names -> reference pose
 *  Hash function maps a move name string to a bucket index.
 *  Collisions handled by chaining (linked list in each bucket).
 * ================================================================ */
typedef struct HEntry {
    char           key[MAX_NAME];
    Frame          reference;
    struct HEntry *next;
} HEntry;

typedef struct {
    HEntry *buckets[HASH_SIZE];
} HashTable;

static unsigned int hash_fn(const char *key) {
    unsigned int h = 0;
    while (*key) { h = h * 31 + (unsigned char)(*key++); }
    return h % HASH_SIZE;
}

void ht_init(HashTable *ht) {
    for (int i = 0; i < HASH_SIZE; i++) ht->buckets[i] = NULL;
}

void ht_insert(HashTable *ht, const char *key, Frame ref) {
    unsigned int idx = hash_fn(key);
    HEntry *e = calloc(1, sizeof(HEntry));
    strncpy(e->key, key, MAX_NAME-1);
    e->reference = ref;
    e->next = ht->buckets[idx];
    ht->buckets[idx] = e;
}

HEntry *ht_search(HashTable *ht, const char *key) {
    unsigned int idx = hash_fn(key);
    HEntry *cur = ht->buckets[idx];
    while (cur) {
        if (strcmp(cur->key, key) == 0) return cur;
        cur = cur->next;
    }
    return NULL;
}

void ht_print(HashTable *ht) {
    printf("  Hash Table contents:\n");
    for (int i = 0; i < HASH_SIZE; i++) {
        if (!ht->buckets[i]) continue;
        printf("    Bucket[%2d]: ", i);
        HEntry *cur = ht->buckets[i];
        while (cur) { printf("\"%s\" ", cur->key); cur = cur->next; }
        printf("\n");
    }
}

void ht_free(HashTable *ht) {
    for (int i = 0; i < HASH_SIZE; i++) {
        HEntry *cur = ht->buckets[i], *tmp;
        while (cur) { tmp = cur->next; free(cur); cur = tmp; }
        ht->buckets[i] = NULL;
    }
}


/* ================================================================
 *  UNIT V — GRAPH + BFS + DFS
 *  Used for: pose transition map (which moves follow which)
 *  Vertices = dance moves.  Edges = "this move leads to that move".
 *  BFS visits level by level; DFS goes deep first.
 * ================================================================ */
#define MAX_VERTICES 8

typedef struct GNode { int to; struct GNode *next; } GNode;

typedef struct {
    GNode *adj[MAX_VERTICES];
    char   names[MAX_VERTICES][MAX_NAME];
    int    V;
} Graph;

void graph_init(Graph *g, int V) {
    g->V = V;
    for (int i = 0; i < V; i++) g->adj[i] = NULL;
}

void graph_set_name(Graph *g, int v, const char *name) {
    strncpy(g->names[v], name, MAX_NAME-1);
}

void graph_add_edge(Graph *g, int u, int v) {
    GNode *n = malloc(sizeof(GNode));
    n->to = v; n->next = g->adj[u]; g->adj[u] = n;
}

void graph_bfs(Graph *g, int start) {
    int visited[MAX_VERTICES] = {0};
    int queue[MAX_VERTICES], front=0, rear=0;
    visited[start] = 1; queue[rear++] = start;
    printf("  BFS move chain from \"%s\": ", g->names[start]);
    while (front < rear) {
        int cur = queue[front++];
        printf("[%s] ", g->names[cur]);
        GNode *nb = g->adj[cur];
        while (nb) {
            if (!visited[nb->to]) { visited[nb->to]=1; queue[rear++]=nb->to; }
            nb = nb->next;
        }
    }
    printf("\n");
}

static void dfs_util(Graph *g, int v, int *visited) {
    visited[v] = 1;
    printf("[%s] ", g->names[v]);
    GNode *nb = g->adj[v];
    while (nb) {
        if (!visited[nb->to]) dfs_util(g, nb->to, visited);
        nb = nb->next;
    }
}

void graph_dfs(Graph *g, int start) {
    int visited[MAX_VERTICES] = {0};
    printf("  DFS move chain from \"%s\": ", g->names[start]);
    dfs_util(g, start, visited);
    printf("\n");
}

void graph_free(Graph *g) {
    for (int i = 0; i < g->V; i++) {
        GNode *cur = g->adj[i], *tmp;
        while (cur) { tmp = cur->next; free(cur); cur = tmp; }
    }
}


/* ================================================================
 *  SIMILARITY ENGINE
 *  Computes how closely a dancer's frame matches the reference.
 *  Returns a value from 0.0 (no match) to 1.0 (perfect match).
 * ================================================================ */

/* Distance between two joints */
float joint_dist(Joint a, Joint b) {
    float dx = a.x - b.x, dy = a.y - b.y;
    return sqrtf(dx*dx + dy*dy);
}

/* Compare two full-body frames, return similarity 0.0 – 1.0 */
float frame_similarity(Frame *a, Frame *b) {
    float total = 0.0f;
    for (int j = 0; j < MAX_JOINTS; j++)
        total += joint_dist(a->joints[j], b->joints[j]);
    float avg = total / MAX_JOINTS;
    /* max possible distance across unit square = sqrt(2) ≈ 1.414 */
    float sim = 1.0f - (avg / 1.414f);
    if (sim < 0) sim = 0;
    return sim;
}

/* Label a pose based on simple rules */
void classify_pose(Frame *f, char *out) {
    Joint *j = f->joints;
    /* joint indices: 9=left_wrist, 10=right_wrist, 5=left_shoulder, 6=right_shoulder */
    int arms_up = (j[9].y < j[5].y) && (j[10].y < j[6].y);
    /* joint 11=left_hip, 13=left_knee */
    float hip_knee_gap = fabsf(j[11].y - j[13].y);
    int squat = (hip_knee_gap < 0.12f);

    if      (arms_up && squat) strncpy(out, "squat+arms_up", MAX_NAME-1);
    else if (arms_up)          strncpy(out, "arms_up",       MAX_NAME-1);
    else if (squat)            strncpy(out, "squat",         MAX_NAME-1);
    else                       strncpy(out, "neutral_stand", MAX_NAME-1);
}


/* ================================================================
 *  SAMPLE DATA GENERATOR
 *  Creates realistic-looking body joint coordinates.
 *  In real use, OpenCV (Python) sends these coordinates.
 * ================================================================ */
Frame make_frame(int id, float jitter) {
    Frame f;
    f.id = id;
    f.timestamp = id * 0.033f; /* ~30fps */

    /* A standing T-pose as the base skeleton */
    float bx[MAX_JOINTS] = {0.50,0.48,0.52,0.46,0.54,0.40,0.60,
                              0.30,0.70,0.20,0.80,0.44,0.56,
                              0.44,0.56,0.44,0.56};
    float by[MAX_JOINTS] = {0.10,0.09,0.09,0.10,0.10,0.20,0.20,
                              0.35,0.35,0.50,0.50,0.50,0.50,
                              0.65,0.65,0.82,0.82};

    for (int j = 0; j < MAX_JOINTS; j++) {
        float noise = jitter * ((float)(rand() % 200 - 100) / 1000.0f);
        f.joints[j].x = bx[j] + noise;
        f.joints[j].y = by[j] + noise;
    }
    classify_pose(&f, f.label);
    return f;
}


/* ================================================================
 *  MAIN PROGRAM
 * ================================================================ */
int main(void) {
    srand((unsigned)time(NULL));

    printf("\n");
    printf("****************************************************\n");
    printf("*         AR DANCE MOVE TRACKER                    *\n");
    printf("*   Two Dancers vs Reference — Similarity Check    *\n");
    printf("****************************************************\n\n");

    /* ──────────────────────────────────────────────────────────
     *  STEP 1: Create reference dance sequence (expert dancer)
     *  Stored in a Doubly Linked List (Unit III)
     * ────────────────────────────────────────────────────────── */
    printf("========================================\n");
    printf(" STEP 1: Load Reference Dance Sequence  \n");
    printf("========================================\n");

    DLinkedList reference;
    dll_init(&reference);
    int NUM_FRAMES = 10;
    for (int i = 0; i < NUM_FRAMES; i++) {
        Frame f = make_frame(i, 0.0f); /* no jitter = perfect reference */
        dll_insert(&reference, f);
    }
    dll_print_forward(&reference);
    dll_print_backward(&reference);
    printf("  -> %d reference frames loaded.\n\n", reference.size);


    /* ──────────────────────────────────────────────────────────
     *  STEP 2: Capture dancer frames via Circular Queue (Unit II)
     *  (Simulates the live camera feed from OpenCV)
     * ────────────────────────────────────────────────────────── */
    printf("========================================\n");
    printf(" STEP 2: Capture Live Frames (Camera)   \n");
    printf("========================================\n");

    CircularQueue live_feed;
    cq_init(&live_feed);

    /* Alice dances well (low jitter=0.3), Bob is rougher (jitter=1.2) */
    Frame alice_raw[MAX_FRAMES], bob_raw[MAX_FRAMES];
    for (int i = 0; i < NUM_FRAMES; i++) {
        alice_raw[i] = make_frame(i, 0.3f);
        bob_raw[i]   = make_frame(i, 1.2f);
        cq_enqueue(&live_feed, alice_raw[i]); /* demo: Alice's feed */
    }
    printf("  Alice's live feed in circular queue:\n");
    cq_print(&live_feed);
    printf("\n");


    /* ──────────────────────────────────────────────────────────
     *  STEP 3: Store captured frames in Singly Linked List (Unit II)
     *  and demonstrate insert + delete
     * ────────────────────────────────────────────────────────── */
    printf("========================================\n");
    printf(" STEP 3: Store Frames in Linked List    \n");
    printf("========================================\n");

    LinkedList alice_list;
    ll_init(&alice_list);
    for (int i = 0; i < NUM_FRAMES; i++)
        ll_insert(&alice_list, alice_raw[i]);

    printf("  Before delete: ");  ll_print(&alice_list);
    ll_delete(&alice_list, 5);    /* remove frame #5 */
    printf("  After  delete: ");  ll_print(&alice_list);
    ll_insert(&alice_list, alice_raw[5]); /* re-add it */
    printf("\n");


    /* ──────────────────────────────────────────────────────────
     *  STEP 4: Sort the frames using Merge Sort (Unit III)
     *  (In case frames arrived out of order from the network)
     * ────────────────────────────────────────────────────────── */
    printf("========================================\n");
    printf(" STEP 4: Sort Frames with Merge Sort    \n");
    printf("========================================\n");

    Frame sort_test[6];
    int   scrambled[] = {4, 1, 5, 2, 3, 0};
    for (int i = 0; i < 6; i++) sort_test[i] = make_frame(scrambled[i], 0);

    printf("  Before sort: ");
    for (int i = 0; i < 6; i++) printf("Frame#%d ", sort_test[i].id);
    merge_sort(sort_test, 0, 5);
    printf("\n  After  sort: ");
    for (int i = 0; i < 6; i++) printf("Frame#%d ", sort_test[i].id);
    printf("\n\n");


    /* ──────────────────────────────────────────────────────────
     *  STEP 5: Build Hash Table of known dance moves (Unit V)
     * ────────────────────────────────────────────────────────── */
    printf("========================================\n");
    printf(" STEP 5: Build Dance Move Dictionary    \n");
    printf("========================================\n");

    HashTable move_dict;
    ht_init(&move_dict);
    const char *move_names[] = {"neutral_stand", "arms_up", "squat",
                                  "squat+arms_up", "lean_left",
                                  "lean_right", "flex_stance"};
    for (int i = 0; i < 7; i++)
        ht_insert(&move_dict, move_names[i], make_frame(i, 0));

    ht_print(&move_dict);

    HEntry *found = ht_search(&move_dict, "arms_up");
    printf("  Search 'arms_up': %s\n\n", found ? "FOUND" : "NOT FOUND");


    /* ──────────────────────────────────────────────────────────
     *  STEP 6: Graph of pose transitions — BFS and DFS (Unit V)
     * ────────────────────────────────────────────────────────── */
    printf("========================================\n");
    printf(" STEP 6: Pose Transition Graph (BFS/DFS)\n");
    printf("========================================\n");

    Graph g;
    graph_init(&g, 6);
    /* 0=neutral, 1=arms_up, 2=squat, 3=lean_left, 4=lean_right, 5=squat+arms */
    graph_set_name(&g, 0, "neutral");
    graph_set_name(&g, 1, "arms_up");
    graph_set_name(&g, 2, "squat");
    graph_set_name(&g, 3, "lean_left");
    graph_set_name(&g, 4, "lean_right");
    graph_set_name(&g, 5, "squat+arms");
    graph_add_edge(&g, 0, 1); /* neutral -> arms_up   */
    graph_add_edge(&g, 0, 2); /* neutral -> squat     */
    graph_add_edge(&g, 0, 3); /* neutral -> lean_left */
    graph_add_edge(&g, 0, 4); /* neutral -> lean_right*/
    graph_add_edge(&g, 1, 5); /* arms_up -> squat+arms*/
    graph_add_edge(&g, 2, 5); /* squat   -> squat+arms*/

    graph_bfs(&g, 0);
    graph_dfs(&g, 0);
    printf("\n");


    /* ──────────────────────────────────────────────────────────
     *  STEP 7: Stack — Undo last frame (Unit I)
     * ────────────────────────────────────────────────────────── */
    printf("========================================\n");
    printf(" STEP 7: Stack — Undo History           \n");
    printf("========================================\n");

    Stack undo;
    stack_init(&undo);
    for (int i = 0; i < 5; i++) stack_push(&undo, alice_raw[i]);
    printf("  History: "); stack_print(&undo);

    Frame popped;
    stack_pop(&undo, &popped);
    printf("  Undid Frame#%d. Stack now: ", popped.id);
    stack_print(&undo);
    printf("\n");


    /* ──────────────────────────────────────────────────────────
     *  STEP 8: MAIN COMPARISON — Dancers vs Reference
     *  Uses BST (Unit IV) to index scores and
     *  Min-Heap (Unit IV) to surface worst frames
     * ────────────────────────────────────────────────────────── */
    printf("========================================\n");
    printf(" STEP 8: Compare Dancers vs Reference   \n");
    printf("========================================\n\n");

    /* Store reference frames in an array for fast indexing */
    Frame ref_arr[MAX_FRAMES];
    int   ref_count = 0;
    DNode *cur = reference.head;
    while (cur && ref_count < MAX_FRAMES) {
        ref_arr[ref_count++] = cur->frame;
        cur = cur->next;
    }

    /* --- Compare each dancer --- */
    const char *dancer_names[] = {"Alice", "Bob"};
    Frame      *dancer_data[]  = {alice_raw, bob_raw};

    for (int d = 0; d < 2; d++) {
        printf("  ------ %s vs Reference ------\n", dancer_names[d]);

        BSTNode *bst  = NULL;
        MinHeap  heap;
        heap_init(&heap);

        float    total_sim = 0.0f;
        float    per_frame[MAX_FRAMES];

        for (int i = 0; i < NUM_FRAMES; i++) {
            Frame *df = &dancer_data[d][i];
            Frame *rf = &ref_arr[i];
            float  sim = frame_similarity(df, rf);
            per_frame[i] = sim;
            total_sim   += sim;

            /* Insert into BST for sorted score index */
            bst = bst_insert(bst, sim, i, df->label);
            /* Insert into Min-Heap to find worst frames */
            heap_push(&heap, sim, i, df->label);
        }

        float overall = (total_sim / NUM_FRAMES) * 100.0f;

        /* BST in-order = scores low to high */
        printf("  BST (scores low to high):\n");
        bst_inorder(bst);

        /* Min-Heap: worst 3 frames to improve */
        printf("  Top 3 frames to IMPROVE:\n");
        for (int k = 0; k < 3 && heap.size > 0; k++) {
            HeapItem worst = heap_pop(&heap);
            printf("    -> Frame#%d [%-14s] only %.1f%% match\n",
                   worst.frame_id, worst.label, worst.score * 100);
        }

        /* Result box */
        printf("\n");
        printf("  +------------------------------------------+\n");
        printf("  |  Dancer  : %-30s|\n", dancer_names[d]);
        printf("  |  Match   : %5.1f%% overall similarity    |\n", overall);
        printf("  +------------------------------------------+\n");

        /* ASCII bar chart */
        printf("  Per-frame match:\n");
        for (int i = 0; i < NUM_FRAMES; i++) {
            float s = per_frame[i];
            int bar = (int)(s * 30);
            printf("  Frame#%-2d |", i);
            for (int b = 0; b < 30; b++) putchar(b < bar ? '#' : ' ');
            printf("| %.1f%%\n", s * 100);
        }
        printf("\n");

        bst_free(bst);
    }


    /* ──────────────────────────────────────────────────────────
     *  STEP 9: Head-to-Head comparison (Alice vs Bob)
     * ────────────────────────────────────────────────────────── */
    printf("========================================\n");
    printf(" STEP 9: Alice vs Bob (Head-to-Head)    \n");
    printf("========================================\n");

    float h2h_total = 0;
    for (int i = 0; i < NUM_FRAMES; i++)
        h2h_total += frame_similarity(&alice_raw[i], &bob_raw[i]);
    float h2h = (h2h_total / NUM_FRAMES) * 100.0f;

    printf("  Alice vs Bob similarity: %.1f%%\n\n", h2h);

    printf("  FINAL LEADERBOARD:\n");
    printf("  +---------------------------+\n");
    float alice_score = 0, bob_score = 0;
    for (int i=0;i<NUM_FRAMES;i++) {
        alice_score += frame_similarity(&alice_raw[i], &ref_arr[i]);
        bob_score   += frame_similarity(&bob_raw[i],   &ref_arr[i]);
    }
    alice_score = alice_score/NUM_FRAMES*100;
    bob_score   = bob_score  /NUM_FRAMES*100;
    printf("  | 1. Alice  ......  %5.1f%%  |\n", alice_score);
    printf("  | 2. Bob    ......  %5.1f%%  |\n", bob_score);
    printf("  +---------------------------+\n");
    printf("\n  %s is a better match to the reference!\n",
           alice_score >= bob_score ? "Alice" : "Bob");


    /* ── Cleanup ── */
    dll_free(&reference);
    ll_free(&alice_list);
    ht_free(&move_dict);
    graph_free(&g);

    printf("\n  All done! Memory cleaned up.\n\n");
    return 0;
}
