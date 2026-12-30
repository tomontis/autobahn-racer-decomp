// Matching decompilation: the 3DGE's Autodesk 3DS loader, its second object (3D engine, /Ox /G6 /Oa; orig
// 0x464150-0x4651DF): the loader's destructor, its node lookups and frame setting, and the key interpolation. The
// original links it as an object of its own right after load3ds.cpp's: the scalar deleting destructor (orig
// 0x464130, emitted with the vtable by the constructor) lies between the constructor and this file's destructor,
// at the end of load3ds.obj's code, where a single object would place it after all of its code (no /Gy here:
// /Gy places it right but folds load3ds.cpp's identical chunk handlers). The removals' out-of-line copy (orig
// 0x4651E0) is this file's, after its code. The declarations are load3ds.cpp's (it defines every global). Visual
// C++ 6.0 SP4, compared with ar.bin by tools/matching/cmpfn.py.
#include <string.h>
#include <math.h>
#include <iostream.h>
#include <fstream.h>
#include "image.h"
#include "string3dge.h"
#include "vec3.h"
#include "vec2.h"
#include "color3.h"
#include "matrix.h"
#include "material.h"
#include "texture.h"
#include "extent.h"
#include "mesh.h"
#include "node.h"
#include "meshvertex.h"
#include "meshface.h"
#include "objectnode.h"
#include "camera.h"
#include "light.h"
#include "fog.h"
#include "scene.h"
#include "lstream.h"
#include "texturelist.h"

// Vec3's members that the original has expanded in place in this file (vec3.h)
inline Vec3::Vec3(float ax, float ay, float az) { x = ax; y = ay; z = az; }
inline Vec3 Vec3::operator+(const Vec3 &v) const { return Vec3(x + v.x, y + v.y, z + v.z); }
inline Vec3 Vec3::operator-(const Vec3 &v) const { return Vec3(x - v.x, y - v.y, z - v.z); }
#include "vecfuncs.h"
#include "sceneloader.h"
#include "quat.h"
#include "loader3ds.h"
#include "mathmatrix.h"


// orig 0x464150 (the scalar deleting destructor, orig 0x464130, comes with the vtable): the records' links freed, not
// the records, then the scene loader's lists.
Loader3DS::~Loader3DS()
{
    delete filename;
    delete path;
}

// orig 0x464250: a record's node by the record's name
Node *Loader3DS::FindByName(const char *name)
{
    for (RecordLink *l = records.head; l; l = l->next) {
        Node3DS *r = l->item;
        if (!strcmp(name, r->name.c_str())) return r->node;
    }
    return 0;
}

// orig 0x4642C0: a record's node by its keyframer id
Node *Loader3DS::FindById(unsigned int id)
{
    for (RecordLink *l = records.head; l; l = l->next) {
        Node3DS *r = l->item;
        if (r->id == id) return r->node;
    }
    return 0;
}

// orig 0x4642F0: the target node whose name starts with the name given
Node *Loader3DS::FindTarget(const char *name)
{
    int n = strlen(name);
    for (RecordLink *l = records.head; l; l = l->next) {
        Node3DS *r = l->item;
        if (r->kind == 5 && !strncmp(name, r->node->name.c_str(), n)) return r->node;
    }
    return 0;
}

// orig 0x464350: every record's node at the frame: the position, the rotation, the roll applied in the node's frame
// (lost for a camera with a target: the scene's update aims it again) and a camera's field of view as its zoom. The
// rotation is copied row by row out of the returned temporary (as in Matrix::SetEuler; Matrix's operator= stays the
// out-of-line copy that Chunk_TriMesh calls: made inline, it expands there too), the source's address taken after the
// call, the node's matrix before the inverse
void Loader3DS::SetFrame(float frame)
{
    for (RecordLink *l = records.head; l; l = l->next) {
        Node3DS *r = l->item;
        if (!r) continue;
        if (r->pos_track) {
            r->pos_track->Update(frame);
            r->node->pos = ((PosKey *)r->pos_track->proto)->value;
        }
        if (r->rot_track) {
            r->rot_track->Update(frame);
            float (*s)[4] = (float (*)[4])&((RotKey *)r->rot_track->proto)->value.ToMatrix();
            float (*d)[4] = (float (*)[4])&r->node->rot;
            for (int i = 0; i < 4; i++) {
                d[i][0] = s[i][0];
                d[i][1] = s[i][1];
                d[i][2] = s[i][2];
                d[i][3] = s[i][3];
            }
        }
        if (r->roll_track) {
            r->roll_track->Update(frame);
            Matrix roll;
            roll.SetEuler(0, 0, ((FloatKey *)r->roll_track->proto)->value);
            Matrix *rot = &r->node->rot;
            MathMatrix inv;
            inv.SetInverse3(roll);
            rot->Invert3();
            rot->Mul3(inv);
            rot->Invert3();
        }
        if (r->fov_track && r->kind == 3) {
            r->fov_track->Update(frame);
            ((Camera *)r->node)->SetZoom(1.0f / (float)tan((((FloatKey *)r->fov_track->proto)->value * 3.1415927f / 180.0f) * 0.5f));
        }
    }
}

float Ease(float from, float to, float t);
// One component of a key's tangents: the differences to its neighbours weighted by the key's coefficients (FloatKey's;
// the parameter forms are numbering levers, see FloatKey::Interpolate)
inline void Tangent(const float &p, double k, float n, float &in, float &out, const float &ksm, float ksp, float kdm, float kdp)
{
    float d1 = k - p;
    float d2 = n - k;
    in = ksm * d1 + ksp * d2;
    out = kdm * d1 + kdp * d2;
}
// The second key's (FloatKey_Tangents2): the differences come in as values (the helper's own locals) and ksp by
// reference, so the ksp * d2 product has no argument marker
inline void Tangent3(float &in, float &out, const float &ksm, const float &ksp, float kdm, float kdp, float d1, float d2)
{
    in = ksm * d1 + ksp * d2;
    out = kdm * d1 + kdp * d2;
}
// PosKey's: the key's own value as a double, ksm and ksp by reference: their markers renumber the products' operands,
// so each in-product loads the coefficient as the original (fld [k]; fmul st,st(1))
inline void PosTangent(float p, double k, float n, float &in, float &out, const float &ksm, const float &ksp,
                       float kdm, float kdp)
{
    float d1 = k - p;
    double d2 = n - k;
    in = ksm * d1 + (float)(ksp * d2);
    out = kdm * d1 + kdp * d2;
}

// a's tangents from its neighbours p and b: the four coefficients (tension, continuity, bias, frame distances), then
// each component. One inline function called for both keys. The empty goto/label pairs leave no code; each label is
// an entry in VC6's scheduling window (0x51 entries), so the next window starts where the original's does.
__forceinline void PosDeriv(PosKey *p, PosKey *a, PosKey *b)
{
    float dt = (float)(b->frame - p->frame) * 0.5f;
    float adj_in = (float)(a->frame - p->frame) / dt;
    float adj_out = (float)(b->frame - a->frame) / dt;
    float c = (float)fabs(a->continuity);
    adj_in = c + adj_in - c * adj_in;
    adj_out = c + adj_out - c * adj_out;
    float cm = 1.0f - a->continuity;
    float tm = (1.0f - a->tension) * 0.5f;
    goto C1; C1: goto C2; C2: goto C3; C3: goto C4; C4: goto C5; C5: goto C6; C6: goto C7; C7: goto C8; C8: goto C9; C9: goto C10; C10:
    goto C11; C11: goto C12; C12: goto C13; C13: goto C14; C14: goto C15; C15: goto C16; C16: goto C17; C17: goto C18; C18: goto C19; C19: goto C20; C20:
    goto C21; C21: goto C22; C22: goto C23; C23: goto C24; C24: goto C25; C25: goto C26; C26: goto C27; C27: goto C28; C28: goto C29; C29: goto C30; C30:
    goto C31; C31: goto C32; C32: goto C33; C33: goto C34; C34: goto C35; C35: goto C36; C36: goto C37; C37: goto C38; C38: goto C39; C39: goto C40; C40:
    goto C41; C41: goto C42; C42: goto C43; C43: goto C44; C44: goto C45; C45: goto C46; C46: goto C47; C47: goto C48; C48: goto C49; C49: goto C50; C50:
    goto C51; C51: goto C52; C52: goto C53; C53: goto C54; C54: goto C55; C55: goto C56; C56: goto C57; C57: goto C58; C58: goto C59; C59: goto C60; C60:
    goto C61; C61: goto C62; C62: goto C63; C63: goto C64; C64: goto C65; C65: goto C66; C66: goto C67; C67: goto C68; C68: goto C69; C69: goto C70; C70:
    goto C71; C71: goto C72; C72: goto C73; C73:;
    float bm = 1.0f - a->bias;
    float bp = 2.0f - bm;
    float tmcm = tm * cm;
    float cp = 2.0f - cm;
    float tmcp = tm * cp;
    float k[4];
    k[0] = tmcm * bp * adj_in;
    k[1] = tmcp * bm * adj_in;
    k[2] = tmcp * bp * adj_out;
    k[3] = tmcm * bm * adj_out;
    PosTangent(p->value.x, a->value.x, b->value.x, a->tan_in.x, a->tan_out.x, k[0], k[1], k[2], k[3]);
    PosTangent(p->value.y, a->value.y, b->value.y, a->tan_in.y, a->tan_out.y, k[0], k[1], k[2], k[3]);
    PosTangent(p->value.z, a->value.z, b->value.z, a->tan_in.z, a->tan_out.z, k[0], k[1], k[2], k[3]);
}
// a value read through a reference (a grouping marker: it orders value.x's products)
inline float Rf(const float &x) { return x; }

// orig 0x4644C0: the Kochanek-Bartels spline between k0 and k1: both keys' tangents from their neighbours (the last key
// is its own next), then the Hermite blend at the eased t. One inline PosDeriv called twice, k widened to double in
// PosTangent (the order of its products), the weights as a float h[4], the blend's sums grouped by hand (the original's
// were probably flat: with about 640 more value numbers before them r0.x's wraps past 0x800 and flat sums give the same
// order), and the label padding before the coefficients and between the blend's x and y.
void PosKey::Interpolate(Key *pp, Key *p, Key *k0, Key *k1, float t)
{
    PosKey *a = (PosKey *)k0;
    PosKey *b = (PosKey *)k1;
    PosKey *n = (PosKey *)(k1->next ? k1->next : k1);
    if (p == k0 && k0 == k1) {
        value = a->value;
        return;
    }
    PosDeriv((PosKey *)p, a, b);
    PosDeriv(a, b, n);
    t = Ease(a->ease_from, b->ease_to, t);
    float t2 = t * t;
    float t3 = t2 * t;
    float h[4];
    h[0] = 2.0f * t3 - 3.0f * t2 + 1.0f;
    h[1] = 3.0f * t2 - 2.0f * t3;
    h[2] = t3 - 2.0f * t2 + t;
    h[3] = t3 - t2;
    value.x = h[1] * b->value.x + (Rf(h[2]) * a->tan_out.x + ((h[0] * a->value.x) + h[3] * b->tan_in.x));
    goto B1; B1: goto B2; B2: goto B3; B3: goto B4; B4: goto B5; B5: goto B6; B6: goto B7; B7: goto B8; B8: goto B9; B9: goto B10; B10:
    goto B11; B11: goto B12; B12: goto B13; B13: goto B14; B14: goto B15; B15: goto B16; B16: goto B17; B17: goto B18; B18: goto B19; B19: goto B20; B20:
    goto B21; B21: goto B22; B22: goto B23; B23: goto B24; B24: goto B25; B25: goto B26; B26: goto B27; B27: goto B28; B28: goto B29; B29: goto B30; B30:
    goto B31; B31: goto B32; B32: goto B33; B33: goto B34; B34: goto B35; B35: goto B36; B36: goto B37; B37: goto B38; B38: goto B39; B39: goto B40; B40:
    goto B41; B41: goto B42; B42: goto B43; B43: goto B44; B44: goto B45; B45: goto B46; B46: goto B47; B47: goto B48; B48: goto B49; B49: goto B50; B50:
    goto B51; B51: goto B52; B52: goto B53; B53: goto B54; B54: goto B55; B55: goto B56; B56: goto B57; B57: goto B58; B58: goto B59; B59: goto B60; B60:
    goto B61; B61: goto B62; B62: goto B63; B63: goto B64; B64: goto B65; B65: goto B66; B66: goto B67; B67: goto B68; B68: goto B69; B69: goto B70; B70:
    goto B71; B71:;
    value.y = h[2] * a->tan_out.y + (h[3] * b->tan_in.y + (h[0] * a->value.y + h[1] * b->value.y));
    value.z = h[2] * a->tan_out.z + (h[3] * b->tan_in.z + (h[0] * a->value.z + h[1] * b->value.z));
}

// orig 0x4648E0 (cdecl): the ease curve: t sped up over the first part (from) and slowed over the last (to). Original
// bug, kept: a t below 0 (see Track::Update) divides by 0 when from is 0 and to isn't. No key in the game's models has
// an ease, so there it always returns t
float Ease(float from, float to, float t)
{
    float s = from + to;
    if (s == 0) return t;
    if (s > 1.0f) {
        float r = 1.0f / s;
        from *= r;
        to *= r;
    }
    float k = 1.0f / (2.0f - from - to);
    if (t < from) return k / from * t * t;
    if (t < 1.0f - to) return k * (2.0f * t - from);
    t = 1.0f - t;
    return 1.0f - k / to * t * t;
}

// orig 0x4649B0: the squad between k0 and k1 at the eased t through the control rotations
void RotKey::Interpolate(Key *pp, Key *p, Key *k0, Key *k1, float t)
{
    RotKey *a = (RotKey *)k0;
    RotKey *b = (RotKey *)k1;
    if (p == k0 && k0 == k1) {
        value = a->value;
        return;
    }
    float u = Ease(a->ease_from, b->ease_to, t);
    Controls(p, k0, k1);
    value.Squad(a->value, ctrl0, ctrl1, b->value, u);
}

// orig 0x464A30: the squad's control rotations at k0 (between p and k1) into ctrl0 and ctrl1: the logs of the rotations
// from the neighbours to k0 (original bug, kept: a neighbour on the far side is replaced by its conjugate, the inverse
// rotation, instead of by its negative; the test for a value beyond a full turn compares w, which is never above 1, so
// it never holds), weighted by k0's tension, continuity and bias, and k0's rotation turned by their exponentials.
// Original bug, kept: the squad needs k0's outgoing and k1's incoming control, but both come from k0 here, and the
// second log runs from the next key to k0, the reverse of what the weights expect: in a steady turn both controls fall
// about halfway between the keys, so it speeds up and slows down. ctrl0 reads k0's rotation through a pointer with two
// definitions (address temporaries of its own, not ctrl1's) after unused reads that number qa's fields w, y, x, z; its
// first product converted to double gets the grouping marker that orders the x row, and the 4-value constructor's first
// parameter as double numbers the temporaries so that the other rows follow. That marker is one scheduling entry more
// than the original has: the 80 empty goto/label pairs between the Exp calls (no code; each label is an entry) start
// the next region one entry later. ksm's product as adj_in * (tmcm * bp) orders ctrl1's z row. The neighbour's copy and
// the conjugate's constructor are calls in the original (its inline budget; their copies follow at 0x464EB0/0x464ED0),
// the other copies expanded: declared out of line here. The temporaries in their blocks (one shared one takes the
// busiest slot) and the frame difference converted on its own give the original's slots and fild.
void RotKey::Controls(Key *p, Key *k0, Key *k1)
{
    RotKey *kp = (RotKey *)p;
    RotKey *a = (RotKey *)k0;
    RotKey *b = (RotKey *)k1;
    Quat g1, g2;
    if (a->value.w > 6.2831755f) {
        g1 = a->value;
        g1.Log();
    } else {
        Quat q;
        q.Set(kp->value);
        if (q.Cos(a->value) < 0) {
            Quat t;
            t.Set(-q.x, -q.y, -q.z, q.w);
            q = t;
        }
        g1 = q;
        g1.LnDif(a->value);
    }
    if (b->value.w > 6.2831755f) {
        g2 = b->value;
        g2.Log();
    } else {
        Quat q;
        q.Set(b->value);
        if (q.Cos(a->value) < 0) {
            Quat t;
            t.Set(-q.x, -q.y, -q.z, q.w);
            q = t;
        }
        g2 = q;
        g2.LnDif(a->value);
    }
    float dt = (float)(b->frame - kp->frame) * 0.5f;
    float adj_in = (float)(a->frame - kp->frame) / dt;
    float f = (float)(b->frame - a->frame);
    float adj_out = f / dt;
    float c = (float)fabs(a->continuity);
    adj_in = c + adj_in - c * adj_in;
    adj_out = c + adj_out - c * adj_out;
    float cm = 1.0f - a->continuity;
    float tm = (1.0f - a->tension) * 0.5f;
    float bm = 1.0f - a->bias;
    float bp = 2.0f - bm;
    float tmcm = tm * cm;
    float cp = 2.0f - cm;
    float tmcp = tm * cp;
    float ksm = 1.0f - adj_in * (tmcm * bp);
    float ksp = -(tmcp * bm * adj_in);
    float kdm = tmcp * bp * adj_out;
    float kdp = tmcm * bm * adj_out - 1.0f;
    Quat qa, qb;
    for (int i = 0; i < 4; i++) {
        ((float *)&qa)[i] = (kdm * ((float *)&g1)[i] + kdp * ((float *)&g2)[i]) * 0.5f;
        ((float *)&qb)[i] = (ksm * ((float *)&g1)[i] + ksp * ((float *)&g2)[i]) * 0.5f;
    }
    qa.Exp();
    // Not logic, down to `else pw = pv;`: the goto pads, the four reads without effect and the test with equal arms leave no
    // code; they only steer VC6 (scheduling window, operand and register choice)
    goto L1; L1: goto L2; L2: goto L3; L3: goto L4; L4: goto L5; L5: goto L6; L6: goto L7; L7: goto L8; L8: goto L9; L9: goto L10; L10:
    goto L11; L11: goto L12; L12: goto L13; L13: goto L14; L14: goto L15; L15: goto L16; L16: goto L17; L17: goto L18; L18: goto L19; L19: goto L20; L20:
    goto L21; L21: goto L22; L22: goto L23; L23: goto L24; L24: goto L25; L25: goto L26; L26: goto L27; L27: goto L28; L28: goto L29; L29: goto L30; L30:
    goto L31; L31: goto L32; L32: goto L33; L33: goto L34; L34: goto L35; L35: goto L36; L36: goto L37; L37: goto L38; L38: goto L39; L39: goto L40; L40:
    goto L41; L41: goto L42; L42: goto L43; L43: goto L44; L44: goto L45; L45: goto L46; L46: goto L47; L47: goto L48; L48: goto L49; L49: goto L50; L50:
    goto L51; L51: goto L52; L52: goto L53; L53: goto L54; L54: goto L55; L55: goto L56; L56: goto L57; L57: goto L58; L58: goto L59; L59: goto L60; L60:
    goto L61; L61: goto L62; L62: goto L63; L63: goto L64; L64: goto L65; L65: goto L66; L66: goto L67; L67: goto L68; L68: goto L69; L69: goto L70; L70:
    goto L71; L71: goto L72; L72: goto L73; L73: goto L74; L74: goto L75; L75: goto L76; L76: goto L77; L77: goto L78; L78: goto L79; L79: goto L80; L80:
    qb.Exp();
    qa.w;
    qa.y;
    qa.x;
    qa.z;
    const Quat &v = a->value;
    const Quat *pv = &a->value;
    const Quat *pw;
    if (pv) pw = pv; else pw = pv;
    ctrl0 = Quat((double)(pw->y * qa.z) + qa.w * pw->x + pw->w * qa.x - qa.y * pw->z, pw->y * qa.w + pw->w * qa.y + qa.x * pw->z - pw->x * qa.z,
                  pw->w * qa.z + qa.w * pw->z + qa.y * pw->x - pw->y * qa.x, pw->w * qa.w - qa.x * pw->x - pw->y * qa.y - qa.z * pw->z);
    ctrl1 = Quat(v.y * qb.z + qb.w * v.x + v.w * qb.x - qb.y * v.z, v.y * qb.w + v.w * qb.y + qb.x * v.z - v.x * qb.z,
                  v.w * qb.z + qb.w * v.z + qb.y * v.x - v.y * qb.x, v.w * qb.w - qb.x * v.x - v.y * qb.y - qb.z * v.z);
}

// orig 0x464EB0: in the original the out-of-line copy of Quat's 4-value constructor (and 0x464ED0 of operator=),
// emitted after RotKey::Controls, their first caller that does not expand them; here functions of their own
Quat &Quat::Set(float ax, float ay, float az, float aw)
{
    x = ax;
    y = ay;
    z = az;
    w = aw;
    return *this;
}

// orig 0x464ED0
void Quat::Set(const Quat &q)
{
    x = q.x;
    y = q.y;
    z = q.z;
    w = q.w;
}

// One key's tangents from its neighbours (FloatKey::Interpolate calls it for k0 and for k1; each expansion has its
// own locals, so the first key's coefficient slots are free for the copy of its out tangent, as in the original).
inline void FloatKey_Tangents(FloatKey *prev, FloatKey *key, FloatKey *next)
{
    float dt = (float)(next->frame - prev->frame) * 0.5f;
    float adj_in = (float)(key->frame - prev->frame) / dt;
    float adj_out = (float)(next->frame - key->frame) / dt;
    float c = (float)fabs(key->continuity);
    adj_in = c + adj_in - c * adj_in;
    adj_out = c + adj_out - c * adj_out;
    float cm = 1.0f - key->continuity;
    float tm = (1.0f - key->tension) * 0.5f;
    float bm = 1.0f - key->bias;
    float bp = 2.0f - bm;
    float tmcm = tm * cm;
    float cp = 2.0f - cm;
    float tmcp = tm * cp;
    float k[4];
    k[0] = tmcm * bp * adj_in;
    k[1] = tmcp * bm * adj_in;
    k[2] = tmcp * bp * adj_out;
    k[3] = tmcm * bm * adj_out;
    Tangent(prev->value, key->value, next->value, key->tan_in, key->tan_out, k[0], k[1], k[2], k[3]);
}
// The second key's: as FloatKey_Tangents, with the differences d1 and d2 as its own locals passed to Tangent3. c2
// numbers a local when its first use is met and an array element when its first store is met (traced at the allocator,
// 0x107018B8, and the field-symbol routine, 0x107040C4), and VC6 orders a product's operands by those numbers (larger
// first). The original's order needs k[0] < d1, d2 < k[1]: the (void) statements are a stand-in that gives d1 and d2
// their numbers between the two stores (no code).
inline void FloatKey_Tangents2(FloatKey *prev, FloatKey *key, FloatKey *next)
{
    float dt = (float)(next->frame - prev->frame) * 0.5f;
    float adj_in = (float)(key->frame - prev->frame) / dt;
    float adj_out = (float)(next->frame - key->frame) / dt;
    float c = (float)fabs(key->continuity);
    adj_in = c + adj_in - c * adj_in;
    adj_out = c + adj_out - c * adj_out;
    float cm = 1.0f - key->continuity;
    float tm = (1.0f - key->tension) * 0.5f;
    float bm = 1.0f - key->bias;
    float bp = 2.0f - bm;
    float tmcm = tm * cm;
    float cp = 2.0f - cm;
    float tmcp = tm * cp;
    float k[4];
    k[0] = tmcm * bp * adj_in;
    float d1, d2;
    (void)d1; (void)d2;
    k[1] = tmcp * bm * adj_in;
    k[2] = tmcp * bp * adj_out;
    k[3] = tmcm * bm * adj_out;
    {
        double kv = key->value;
        d1 = kv - prev->value;
        d2 = next->value - kv;
    }
    Tangent3(key->tan_in, key->tan_out, k[0], k[1], k[2], k[3], d1, d2);
}

// orig 0x464EF0: as PosKey's, for one value. The second key through FloatKey_Tangents2/Tangent3 (above). The blend is
// grouped as h0 a + (h2 r0 + (h1 b + h3 r1)): VC6 sorts a flat sum by its operand ids, and each group's marker ranks it
// first. Tangent takes k as a double and p and ksm by const reference, and each key's tangents go through an inline
// helper with locals of its own; all three decide operand and store orders, not values.
void FloatKey::Interpolate(Key *pp, Key *p, Key *k0, Key *k1, float t)
{
    FloatKey *a = (FloatKey *)k0;
    FloatKey *b = (FloatKey *)k1;
    FloatKey *n = (FloatKey *)(k1->next ? k1->next : k1);
    if (p == k0 && k0 == k1) {
        value = a->value;
        return;
    }
    FloatKey *kp = (FloatKey *)p;
    FloatKey_Tangents(kp, a, b);
    FloatKey_Tangents2(a, b, n);
    float r0 = a->tan_out;
    float r1 = b->tan_in;

    t = Ease(a->ease_from, b->ease_to, t);
    float t2 = t * t;
    float t3 = t2 * t;
    float h[4];
    h[0] = 2.0f * t3 - 3.0f * t2 + 1.0f;
    h[1] = 3.0f * t2 - 2.0f * t3;
    h[2] = t3 - 2.0f * t2 + t;
    h[3] = t3 - t2;
    value = h[0] * a->value + (h[2] * r0 + (h[1] * b->value + h[3] * r1));
}
