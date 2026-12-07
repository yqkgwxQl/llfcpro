#ifndef COLORPAGE_H
#define COLORPAGE_H

#include <QWidget>

namespace Ui {
class ColorPage;
}

class ColorPage : public QWidget
{
    Q_OBJECT

public:
    explicit ColorPage(QWidget *parent = nullptr);
    ~ColorPage();

private:
    Ui::ColorPage *ui;
};

#endif // COLORPAGE_H
