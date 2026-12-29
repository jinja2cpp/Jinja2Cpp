#include <jinja2cpp/utils/ordered_map.h>

#include <chrono>
#include <cstdio>
#include <string>
#include <vector>

using Map = jinja2::OrderedMap<std::string, int>;

static std::string Key(int i) { return "key" + std::to_string(i); }

static Map Make(int n)
{
    Map m;
    for (int i = 0; i < n; ++i)
        m.try_emplace(Key(i), i);
    return m;
}

template<typename F>
static double Time(F&& f)
{
    auto start = std::chrono::steady_clock::now();
    f();
    return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count();
}

int main()
{
    std::setvbuf(stdout, nullptr, _IONBF, 0);
#ifdef _ITERATOR_DEBUG_LEVEL
    std::printf("_ITERATOR_DEBUG_LEVEL=%d\n", _ITERATOR_DEBUG_LEVEL);
#endif
    for (int n : { 2000, 10000, 40000 })
    {
        std::vector<std::string> keys;
        for (int i = 0; i < n; ++i)
            keys.push_back(Key(i));

        Map m;
        double build = Time([&] { m = Make(n); });
        double find = Time([&] {
            for (auto& k : keys)
                if (m.find(k) == m.end())
                    std::printf("lost %s\n", k.c_str());
        });
        double front = Time([&] {
            for (auto& k : keys)
                m.erase(k);
        });
        m = Make(n);
        double back = Time([&] {
            for (auto p = keys.rbegin(); p != keys.rend(); ++p)
                m.erase(*p);
        });
        m = Make(n);
        double begin = Time([&] {
            while (!m.empty())
                m.erase(m.begin());
        });
        m = Make(n);
        Map other;
        // 1000 move assignments and 1000 swaps of the full map
        double move = Time([&] {
            for (int i = 0; i < 500; ++i)
            {
                other = std::move(m);
                m = std::move(other);
                m.swap(other);
                other.swap(m);
            }
        });
        double destroy = Time([&] { Map gone = std::move(m); });
        std::printf("n=%6d build=%9.1f find=%9.1f erase_front=%10.1f erase_back=%10.1f erase_begin=%10.1f moves=%8.2f destroy=%8.1f ms\n",
            n, build, find, front, back, begin, move, destroy);
    }
}
