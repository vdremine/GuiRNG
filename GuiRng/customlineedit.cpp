#include "customlineedit.h"

#include <QTimer>
#include <QMouseEvent>

CustomLineEdit::CustomLineEdit(QWidget* parent) :
    QLineEdit(parent)
{
}

void CustomLineEdit::focusInEvent(QFocusEvent *e)
{
    QLineEdit::focusInEvent(e);

    QTimer::singleShot(0, this, &QLineEdit::selectAll);

}

void CustomLineEdit::focusOutEvent(QFocusEvent *e)
{
    QLineEdit::focusOutEvent(e);

}

void CustomLineEdit::mousePressEvent(QMouseEvent *event)
{
    QLineEdit::mousePressEvent(event);

    if( hasFocus() )
    {
        return;
    }

    if(event->button() == Qt::LeftButton)
    {

        setFocus();
    }
}
