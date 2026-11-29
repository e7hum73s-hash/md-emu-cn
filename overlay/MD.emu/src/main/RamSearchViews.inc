// SPDX-License-Identifier: GPL-3.0-or-later
// Included within namespace EmuEx, after MainAppHelper is defined.
#ifdef LSB_FIRST
static constexpr bool mdRamSwapped = true;
#else
static constexpr bool mdRamSwapped = false;
#endif

class RamResultView : public TableView, public MainAppHelper
{
    std::uint32_t offset;
    unsigned width;
    std::uint64_t generation;
    TextMenuItem valueInfo{"", attachParams()};
    TextMenuItem change{"修改数值", attachParams(), [this](const Input::Event& e){ prompt(false, e); }};
    TextMenuItem freeze{"设置并锁定数值", attachParams(), [this](const Input::Event& e){ prompt(true, e); }};
    TextMenuItem unfreeze{"解除此地址锁定", attachParams(), [this]
    {
        if(!checkSession()) return;
        system().ramSearch.unlock(offset, width); refresh();
    }};
    std::array<MenuItem*, 4> items{&valueInfo, &change, &freeze, &unfreeze};

    bool checkSession()
    {
        if(!system().ramSearchAvailable() || system().ramSearch.generation != generation)
        {
            app().postErrorMessage("游戏或存档已改变，请重新搜索");
            return false;
        }
        return true;
    }
    void refresh()
    {
        bool valid = system().ramSearchAvailable() && system().ramSearch.generation == generation;
        change.setActive(valid); freeze.setActive(valid);
        unfreeze.setActive(valid && system().ramSearch.isLocked(offset, width));
        valueInfo.setName(valid ? std::format("当前值：{}  /  0x{:X}",
            MdRamSearch::read(work_ram, offset, width, mdRamSwapped),
            MdRamSearch::read(work_ram, offset, width, mdRamSwapped)) : "搜索已失效，请返回重新搜索");
        place(); postDraw();
    }
    void prompt(bool lockValue, const Input::Event& e)
    {
        if(!checkSession()) return;
        pushAndShowNewCollectValueInputView<const char*>(attachParams(), e,
            std::format("输入新值（0～{}，支持 0x 十六进制）", MdRamSearch::maximum(width)),
            std::to_string(MdRamSearch::read(work_ram, offset, width, mdRamSwapped)),
            [this, lockValue](CollectTextInputView&, const char* text)
            {
                if(!checkSession()) return false;
                std::uint32_t value;
                if(!MdRamSearch::parse(text, width, value))
                { app().postErrorMessage("数值格式错误或超出所选类型范围"); return false; }
                auto& search = system().ramSearch;
                bool ok = lockValue ? search.lock(work_ram, offset, width, value, mdRamSwapped) :
                    search.set(work_ram, offset, width, value, mdRamSwapped);
                if(!ok)
                { app().postErrorMessage("地址与其他锁定项重叠，或已达到 256 项锁定上限"); return false; }
                refresh();
                app().postMessage(lockValue ? "已锁定；可在锁定列表中解除" : "已修改数值");
                return true;
            });
    }
public:
    RamResultView(ViewAttachParams attach, std::uint32_t off, unsigned w):
        TableView{std::format("地址 {:06X} · {} 位", 0xFF0000u + off, w * 8), attach, items},
        offset{off}, width{w}, generation{system().ramSearch.generation}
    { valueInfo.setSelectable(false); }
    void onShow() override { refresh(); TableView::onShow(); }
};

class RamResultsView : public TableView, public MainAppHelper
{
    static constexpr std::size_t pageSize = 64;
    bool showLocks;
    std::size_t page = 0;
    std::vector<TextMenuItem> rows;
    void rebuild()
    {
        clearSelection();
        rows.clear();
        auto& search = system().ramSearch;
        std::size_t count = showLocks ? search.locks.size() : search.results.size();
        if(!system().ramSearchAvailable()) count = 0;
        auto pages = std::max(std::size_t{1}, (count + pageSize - 1) / pageSize);
        page = std::min(page, pages - 1);
        rows.reserve(pageSize + 4);
        rows.emplace_back(std::format("共 {} 项 · 第 {}/{} 页", count, page + 1, pages), attachParams());
        rows.back().setSelectable(false);
        if(!count)
        {
            rows.emplace_back(showLocks ? "暂无锁定项" : "没有结果，请返回首次搜索或更换类型", attachParams());
            rows.back().setSelectable(false);
        }
        if(page)
            rows.emplace_back("上一页", attachParams(), [this]{ --page; rebuild(); resetScroll(); place(); postDraw(); });
        for(std::size_t i = page * pageSize; i < std::min(count, (page + 1) * pageSize); ++i)
        {
            auto off = showLocks ? search.locks[i].offset : search.results[i];
            auto w = showLocks ? search.locks[i].width : search.width;
            auto value = MdRamSearch::read(work_ram, off, w, mdRamSwapped);
            rows.emplace_back(std::format("{:06X}：{}{}", 0xFF0000u + off, value,
                search.isLocked(off, w) ? "  [锁定]" : ""), attachParams(),
                [this, i](const Input::Event& e)
                {
                    auto& s = system().ramSearch;
                    if(showLocks)
                    {
                        if(i >= s.locks.size()) return;
                        pushAndShow(makeView<RamResultView>(s.locks[i].offset, s.locks[i].width), e);
                    }
                    else
                    {
                        if(i >= s.results.size()) return;
                        pushAndShow(makeView<RamResultView>(s.results[i], s.width), e);
                    }
                });
        }
        if(page + 1 < pages)
            rows.emplace_back("下一页", attachParams(), [this]{ ++page; rebuild(); resetScroll(); place(); postDraw(); });
    }
public:
    RamResultsView(ViewAttachParams attach, bool locks):
        TableView{locks ? "锁定列表" : "搜索结果", attach, rows}, showLocks{locks} { rebuild(); }
    void onShow() override { rebuild(); place(); TableView::onShow(); }
};

class RamSearchView : public TableView, public MainAppHelper
{
    std::uint64_t pendingGeneration = 0;
    bool pendingFirst = true;
    TextMenuItem type{"", attachParams(), [this]
    {
        auto& s = system().ramSearch;
        s.width = s.width == 1 ? 2 : s.width == 2 ? 4 : 1;
        s.clearResults(); refresh();
    }};
    TextMenuItem firstSearch{"首次搜索（重新扫描）", attachParams(),
        [this](const Input::Event& e){ prompt(true, e); }};
    TextMenuItem nextSearch{"再次筛选当前数值", attachParams(),
        [this](const Input::Event& e){ prompt(false, e); }};
    TextMenuItem results{"", attachParams(),
        [this](const Input::Event& e){ pushAndShow(makeView<RamResultsView>(false), e); }};
    TextMenuItem locks{"", attachParams(),
        [this](const Input::Event& e){ pushAndShow(makeView<RamResultsView>(true), e); }};
    TextMenuItem clearLocks{"解除全部锁定", attachParams(), [this]
    { system().ramSearch.locks.clear(); refresh(); }};
    TextMenuItem clearSearch{"清空搜索结果", attachParams(), [this]
    { system().ramSearch.clearResults(); refresh(); }};
    TextMenuItem resume{"返回游戏，让数值变化", attachParams(), [this]{ app().showEmulation(); }};
    TextMenuItem help{"使用方法与范围", attachParams(), [this]
    {
        app().postMessage(12, false,
            "先搜当前数值，再返回游戏让数值变化，随后再次筛选。\n"
            "点击结果可以修改或锁定。支持 MD 卡带主内存，不含 CD、SMS、加密或小数。\n"
            "重新载入存档、倒带、重启或关闭游戏会清除搜索与锁定。\n"
            "原有金手指可能覆盖相同地址，请避免同时启用冲突项。");
    }};
    std::array<MenuItem*, 9> items{&type, &firstSearch, &nextSearch, &results,
        &locks, &clearLocks, &clearSearch, &resume, &help};
    void refresh()
    {
        auto& s = system().ramSearch;
        type.setName(std::format("数值类型：{} 位整数（点击切换）", s.width * 8));
        results.setName(std::format("查看搜索结果（{} 项）", s.results.size()));
        locks.setName(std::format("查看锁定列表（{} 项）", s.locks.size()));
        bool valid = system().ramSearchAvailable();
        firstSearch.setActive(valid); nextSearch.setActive(valid && s.active);
        results.setActive(valid && s.active); resume.setActive(system().hasContent());
        clearLocks.setActive(!s.locks.empty());
        place(); postDraw();
    }
    void prompt(bool first, const Input::Event& e)
    {
        if(!system().ramSearchAvailable())
        { app().postErrorMessage("当前仅支持 MD 卡带游戏的主内存搜索"); return; }
        pendingGeneration = system().ramSearch.generation;
        pendingFirst = first;
        pushAndShowNewCollectValueInputView<const char*>(attachParams(), e,
            std::format("输入当前数值（0～{}，支持 0x 十六进制）",
                MdRamSearch::maximum(system().ramSearch.width)), "",
            [this](CollectTextInputView&, const char* text)
            {
                auto& s = system().ramSearch;
                if(!system().ramSearchAvailable() || s.generation != pendingGeneration)
                { app().postErrorMessage("游戏或存档已改变，请重新搜索"); return false; }
                std::uint32_t value;
                if(!MdRamSearch::parse(text, s.width, value))
                { app().postErrorMessage("请输入有效整数，且不要超出所选类型范围"); return false; }
                bool ok = pendingFirst ? s.first(work_ram, s.width, value, mdRamSwapped) : s.refine(work_ram, value, mdRamSwapped);
                if(!ok) { app().postErrorMessage("请先执行首次搜索"); return false; }
                refresh();
                app().postMessage(std::format("找到 {} 项；继续筛选或查看结果", s.results.size()));
                return true;
            });
    }
public:
    RamSearchView(ViewAttachParams attach): TableView{"数值搜索", attach, items} {}
    void onShow() override { refresh(); TableView::onShow(); }
};
