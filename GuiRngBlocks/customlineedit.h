#ifndef CUSTOMLINEEDIT_H
#define CUSTOMLINEEDIT_H

#include <QWidget>
#include <QLineEdit>

class CustomLineEdit final : public QLineEdit
{
    Q_OBJECT
public:
    CustomLineEdit(QWidget* parent = nullptr);
    ~CustomLineEdit() final = default;

signals:
  void Focussed();
  void LostFocus();

protected:
  virtual void focusInEvent(QFocusEvent *e);
  virtual void focusOutEvent(QFocusEvent *e);
  virtual void mousePressEvent(QMouseEvent* event);
};

#endif 
