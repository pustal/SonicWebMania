// Sonic 3 & Knuckles for the RSDKv5U engine.
#pragma once

#include <functional>
#include <memory>
#include <vector>

namespace s3k {

struct EntityViews {
    struct View {
        uint8 *raw;
        const void *obj;
        std::function<void()> flush, reload;
    };
    std::vector<std::shared_ptr<void>> holders;
    std::vector<View> views;

    template <class T> T &view(uint8 *b)
    {
        flush();
        auto p = std::make_shared<T>();
        s3k_layout::load(*p, b);
        holders.push_back(p);
        T *t = p.get();
        views.push_back({ b, t, [t, b] { s3k_layout::store(*t, b); }, [t, b] { s3k_layout::load(*t, b); } });
        return *t;
    }
    /** The entity of a view, or null for a struct that is not one. */
    uint8 *raw(const void *obj)
    {
        for (auto &v : views)
            if (v.obj == obj)
                return v.raw;
        return nullptr;
    }
    void flush()
    {
        for (auto &v : views)
            v.flush();
    }
    void reload()
    {
        for (auto &v : views)
            v.reload();
    }
    /** All views written back and ended. */
    void drop()
    {
        flush();
        views.clear();
        holders.clear();
    }
    /** The views of an entity ended without writing them (the entity was destroyed). */
    void forget(uint8 *b)
    {
        for (std::size_t i = views.size(); i-- > 0;)
            if (views[i].raw == b)
                views.erase(views.begin() + static_cast<std::ptrdiff_t>(i));
    }
    /** @p f(entity) for every entity of the class (active ones or all), the views ended after each; @p f returns
     * false to leave the loop. */
    template <class F> void each(uint16 cls, bool activeOnly, F f)
    {
        drop();
        if (cls == TYPE_BLANK)
            return;
        void *entityPtr = nullptr;
        while (activeOnly ? RSDK.GetActiveEntities(cls, &entityPtr) : RSDK.GetAllEntities(cls, &entityPtr)) {
            const bool go = f(reinterpret_cast<uint8 *>(entityPtr));
            drop();
            if (!go) {
                RSDK.BreakForeachLoop();
                break;
            }
        }
    }
};

} // namespace s3k
