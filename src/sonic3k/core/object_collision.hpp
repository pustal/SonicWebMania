// Sonic 3 & Knuckles for the RSDKv5U engine.
#pragma once
#include <cstdint>

namespace s3k_object_collision {

struct Hitbox {
    std::int16_t left = 0, top = 0, right = 0, bottom = 0;
};

struct ObjectEntity {
    std::int32_t x = 0, y = 0;
    std::int32_t vx = 0, vy = 0;
    std::int32_t angle = 0;
    std::int32_t ground_vel = 0;
    std::int32_t tile_collisions = 0;
    std::int32_t on_ground = 0;
    std::uint8_t direction = 0;
    std::uint8_t collision_mode = 0;
};

enum Side { NONE = 0, TOP = 1, LEFT = 2, RIGHT = 3, BOTTOM = 4 };

namespace detail {

inline std::int32_t wrap(std::int64_t v) {
    return static_cast<std::int32_t>(static_cast<std::uint32_t>(static_cast<std::uint64_t>(v)));
}
inline std::int32_t add(std::int32_t a, std::int64_t b) { return wrap(static_cast<std::int64_t>(a)+b); }
inline std::int32_t sub(std::int32_t a, std::int64_t b) { return wrap(static_cast<std::int64_t>(a)-b); }
inline std::int32_t neg(std::int32_t a) { return wrap(-static_cast<std::int64_t>(a)); }
inline std::int32_t abs32(std::int32_t a) { return a<0 ? neg(a) : a; }
inline std::int32_t fixed(std::int32_t px) { return static_cast<std::int32_t>(static_cast<std::uint32_t>(px)<<16); }
inline std::int16_t neg16(std::int16_t v) { return static_cast<std::int16_t>(-static_cast<std::int32_t>(v)); }
inline std::int16_t high_word(std::int32_t v) { return static_cast<std::int16_t>(v>>16); }

struct Box {
    std::int32_t left, top, right, bottom;
};

// The original leaves the box unwritten for directions above 3 (the callers then read
// uninitialised stack); here those take the unmirrored box.
inline Box box_of(const ObjectEntity& e, const Hitbox& h) {
    switch (e.direction) {
    case 1: return {fixed(neg(h.right)), fixed(h.top), fixed(neg(h.left)), fixed(h.bottom)};
    case 2: return {fixed(h.left), fixed(neg(h.bottom)), fixed(h.right), fixed(neg(h.top))};
    case 3: return {fixed(neg(h.right)), fixed(neg(h.bottom)), fixed(neg(h.left)), fixed(neg(h.top))};
    default: return {fixed(h.left), fixed(h.top), fixed(h.right), fixed(h.bottom)};
    }
}

// The platform check mirrors the hitboxes themselves (and back afterwards), in 16 bits.
inline void flip_x(Hitbox& h) {
    const std::int16_t l = h.left, r = h.right;
    h.left = neg16(r);
    h.right = neg16(l);
}
inline void flip_y(Hitbox& h) {
    const std::int16_t t = h.top, b = h.bottom;
    h.top = neg16(b);
    h.bottom = neg16(t);
}
inline void flip(Hitbox& h, std::uint8_t direction) {
    if (direction==1||direction==3) flip_x(h);
    if (direction==2||direction==3) flip_y(h);
}

}  // namespace detail

// whether the two boxes overlap (strictly); a missing entity or hitbox is no touch.
inline bool check_touch(const ObjectEntity* self, const Hitbox* self_box, const ObjectEntity* other,
                        const Hitbox* other_box) {
    using namespace detail;
    if (!self||!other||!self_box||!other_box) return false;
    const Box a = box_of(*self, *self_box), b = box_of(*other, *other_box);
    return add(self->x, a.left)<add(other->x, b.right)&&add(self->x, a.right)>add(other->x, b.left)&&
           add(self->y, a.top)<add(other->y, b.bottom)&&add(other->y, b.top)<add(self->y, a.bottom);
}

// whether the distance in pixels is below the sum of the radii (16.16, in pixels).
inline bool check_circle(const ObjectEntity& self, std::int32_t self_radius, const ObjectEntity& other,
                         std::int32_t other_radius) {
    using namespace detail;
    const std::int32_t dx = sub(self.x, other.x)>>16, dy = sub(self.y, other.y)>>16;
    const std::int32_t r = add(self_radius, other_radius)>>16;
    return add(wrap(static_cast<std::int64_t>(dy)*dy), wrap(static_cast<std::int64_t>(dx)*dx))<
           wrap(static_cast<std::int64_t>(r)*r);
}

// the side of `self` the other entity touches (the boxes overlap inclusively); the side
// with the smaller overlap wins, and the other entity's centre must lie within the overlap range
// minus 4px. With set_values == 1 the other entity is pushed out and stopped (landing on top in
// tile collision mode 1, below in mode 2).
inline int check_box(const ObjectEntity* self, const Hitbox* self_box, ObjectEntity* other, const Hitbox* other_box,
                     std::int32_t set_values) {
    using namespace detail;
    if (!self||!other||!self_box||!other_box) return NONE;
    const Box a = box_of(*self, *self_box), b = box_of(*other, *other_box);
    const std::int32_t tx = self->x, ty = self->y, ox = other->x, oy = other->y;
    int side = NONE;
    if (add(ox, b.left)<=add(tx, a.right)&&add(ox, b.right)>=add(tx, a.left)&&add(oy, b.top)<=add(ty, a.bottom)&&
        add(oy, b.bottom)>=add(ty, a.top)) {
        const std::int32_t cx = add(add(a.left, a.right)>>1, tx), cy = add(add(a.top, a.bottom)>>1, ty);
        const std::int32_t dy_top = abs32(add(sub(sub(oy, ty), a.top), b.bottom));
        const std::int32_t dy_bottom = abs32(add(sub(sub(oy, ty), a.bottom), b.top));
        if (ox<cx) {
            const std::int32_t dx = abs32(add(sub(sub(ox, tx), a.left), b.right));
            if (oy<cy) side = dx<dy_top ? LEFT : TOP;
            else side = dx>=dy_bottom ? BOTTOM : LEFT;
        } else {
            const std::int32_t dx = abs32(add(sub(sub(ox, tx), a.right), b.left));
            if (oy<cy) side = dx>=dy_top ? TOP : RIGHT;
            else side = dx>=dy_bottom ? BOTTOM : RIGHT;
        }
        if (side==TOP||side==BOTTOM) {
            const std::int32_t limit = sub(add(sub(sub(b.right, a.left), b.left), a.right)>>1, 0x40000);
            if (abs32(sub(ox, cx))>limit) side = NONE;
        } else {
            const std::int32_t limit = sub(add(sub(sub(b.bottom, a.top), b.top), a.bottom)>>1, 0x40000);
            if (!(abs32(sub(oy, cy))<limit)) side = NONE;
        }
    }
    if (set_values!=1) return side;
    ObjectEntity& o = *other;
    switch (side) {
    case TOP: {
        o.y = add(sub(ty, b.bottom), a.top);
        std::int32_t vy = o.vy;
        if (vy>0) { o.vy = 0; vy = 0; }
        if (o.tile_collisions==1&&o.on_ground==0&&vy>=0) {
            o.ground_vel = o.vx;
            o.angle = 0;
            o.on_ground = 1;
        }
        break;
    }
    case LEFT: {
        o.x = add(sub(tx, b.right), a.left);
        const std::int32_t v = o.on_ground==1 ? (o.collision_mode==2 ? neg(o.ground_vel) : o.ground_vel) : o.vx;
        if (v>0) { o.vx = 0; o.ground_vel = 0; }
        break;
    }
    case RIGHT: {
        const std::int32_t nx = add(sub(tx, b.left), a.right);
        if (nx>ox) o.x = nx;
        const std::int32_t v = o.on_ground==1 ? (o.collision_mode==2 ? neg(o.ground_vel) : o.ground_vel) : o.vx;
        if (v<0) { o.vx = 0; o.ground_vel = 0; }
        break;
    }
    case BOTTOM: {
        o.y = add(sub(ty, b.top), a.bottom);
        std::int32_t vy = o.vy;
        if (vy<0) { o.vy = 0; vy = 0; }
        if (o.tile_collisions==2&&o.on_ground==0&&vy<=0) {
            o.angle = 0x80;
            o.ground_vel = neg(o.vx);
            o.on_ground = 1;
        }
        break;
    }
    default:
        break;
    }
    return side;
}

// a one-way platform on top of `self` (tile collision mode 1) or below it (other modes,
// the hitbox mirrored vertically): the other entity lands when its bottom crossed the platform's
// surface during its last motion (vy) while not moving away, in pixels. The other's y is set even
// without set_values; set_values == 1 also stops it and puts it on the ground. Both hitboxes are
// mirrored in place for the check and restored afterwards.
inline bool check_platform(const ObjectEntity* self, Hitbox* self_box, ObjectEntity* other, Hitbox* other_box,
                           std::int32_t set_values) {
    using namespace detail;
    if (!self||!other||!self_box||!other_box) return false;
    Hitbox& sh = *self_box;
    Hitbox& oh = *other_box;
    ObjectEntity& o = *other;
    flip(sh, self->direction);
    flip(oh, other->direction);
    const std::int32_t ty = high_word(self->y), tx = high_word(self->x), ox = high_word(o.x);
    const std::int32_t now = high_word(o.y), before = high_word(sub(o.y, o.vy));
    bool hit = false;
    const bool across = sh.left+tx<oh.right+ox&&sh.right+tx>oh.left+ox;
    if (o.tile_collisions==1) {
        if (now+oh.bottom>=sh.top+ty&&before+oh.bottom<=sh.bottom+ty&&across&&o.vy>=0) {
            o.y = add(fixed(sh.top-oh.bottom), self->y);
            if (set_values==1) {
                o.vy = 0;
                if (o.on_ground==0) {
                    o.ground_vel = o.vx;
                    o.angle = 0;
                    o.on_ground = 1;
                }
            }
            hit = true;
        }
    } else {
        flip_y(sh);
        const bool across_y = sh.left+tx<oh.right+ox&&sh.right+tx>oh.left+ox;
        if (before-oh.bottom>=sh.top+ty&&now-oh.bottom<=sh.bottom+ty&&across_y&&o.vy<=0) {
            o.y = add(fixed(sh.bottom+oh.bottom), self->y);
            if (set_values==1) {
                o.vy = 0;
                if (o.on_ground==0) {
                    o.angle = 0x80;
                    o.ground_vel = neg(o.vx);
                    o.on_ground = 1;
                }
            }
            hit = true;
        }
        flip_y(sh);
    }
    flip(sh, self->direction);
    flip(oh, other->direction);
    return hit;
}

}  // namespace s3k_object_collision
