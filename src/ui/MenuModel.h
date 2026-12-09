#pragma once
#include <QString>
#include <vector>

// A list of options with a selection, as pure logic: the Overlay draws it,
// the Game reacts to the chosen id. Moving wraps around.
class MenuModel
{
public:
    struct Option
    {
        int id;
        QString label;
    };

    MenuModel() = default;
    explicit MenuModel(std::vector<Option> options, int selected = 0)
        : m_options(std::move(options)), m_selected(m_options.empty() ? 0 : selected) {}

    const std::vector<Option> &options() const { return m_options; }
    int count() const { return int(m_options.size()); }
    bool empty() const { return m_options.empty(); }

    int selectedIndex() const { return m_selected; }
    int selectedId() const { return empty() ? -1 : m_options[m_selected].id; }
    void select(int index)
    {
        if (index >= 0 && index < count())
            m_selected = index;
    }
    void selectId(int id)
    {
        for (int i = 0; i < count(); ++i)
            if (m_options[i].id == id)
                m_selected = i;
    }
    void move(int delta)
    {
        if (!empty())
            m_selected = ((m_selected + delta) % count() + count()) % count();
    }
    int idAt(int index) const { return index >= 0 && index < count() ? m_options[index].id : -1; }
    QString labelAt(int index) const { return index >= 0 && index < count() ? m_options[index].label : QString(); }
    void setLabel(int id, const QString &label)
    {
        for (auto &o : m_options)
            if (o.id == id)
                o.label = label;
    }

private:
    std::vector<Option> m_options;
    int m_selected = 0;
};
