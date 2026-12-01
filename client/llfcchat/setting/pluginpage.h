#ifndef PLUGINPAGE_H
#define PLUGINPAGE_H

#include <QWidget>

namespace Ui {
class PluginPage;
}

class PluginPage : public QWidget
{
    Q_OBJECT

public:
    explicit PluginPage(QWidget *parent = nullptr);
    ~PluginPage();

private:
    Ui::PluginPage *ui;
};

#endif // PLUGINPAGE_H
