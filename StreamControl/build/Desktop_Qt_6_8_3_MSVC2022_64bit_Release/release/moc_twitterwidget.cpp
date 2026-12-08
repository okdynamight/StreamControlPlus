/****************************************************************************
** Meta object code from reading C++ file 'twitterwidget.h'
**
** Created by: The Qt Meta Object Compiler version 68 (Qt 6.8.3)
**
** WARNING! All changes made in this file will be lost!
*****************************************************************************/

#include "../../../twitterwidget.h"
#include <QtCore/qmetatype.h>

#include <QtCore/qtmochelpers.h>

#include <memory>


#include <QtCore/qxptype_traits.h>
#if !defined(Q_MOC_OUTPUT_REVISION)
#error "The header file 'twitterwidget.h' doesn't include <QObject>."
#elif Q_MOC_OUTPUT_REVISION != 68
#error "This file was generated using the moc from 6.8.3. It"
#error "cannot be used with the include files from this version of Qt."
#error "(The moc has changed too much.)"
#endif

#ifndef Q_CONSTINIT
#define Q_CONSTINIT
#endif

QT_WARNING_PUSH
QT_WARNING_DISABLE_DEPRECATED
QT_WARNING_DISABLE_GCC("-Wuseless-cast")
namespace {
struct qt_meta_tag_ZN13TwitterWidgetE_t {};
} // unnamed namespace


#ifdef QT_MOC_HAS_STRINGDATA
static constexpr auto qt_meta_stringdata_ZN13TwitterWidgetE = QtMocHelpers::stringData(
    "TwitterWidget",
    "fetchTweet",
    "",
    "replyFinished",
    "picFinished",
    "mediaFinished",
    "setPath",
    "setEmbed",
    "getUsername",
    "getTwitterName",
    "getTweetText",
    "getProfilePicFilename",
    "getProfilePicPath",
    "getDate",
    "getJSON",
    "isEmbed",
    "getURLs",
    "QList<QMap<QString,QString>>",
    "getMedia"
);
#else  // !QT_MOC_HAS_STRINGDATA
#error "qtmochelpers.h not found or too old."
#endif // !QT_MOC_HAS_STRINGDATA

Q_CONSTINIT static const uint qt_meta_data_ZN13TwitterWidgetE[] = {

 // content:
      12,       // revision
       0,       // classname
       0,    0, // classinfo
      16,   14, // methods
       0,    0, // properties
       0,    0, // enums/sets
       0,    0, // constructors
       0,       // flags
       0,       // signalCount

 // slots: name, argc, parameters, tag, flags, initial metatype offsets
       1,    0,  110,    2, 0x0a,    1 /* Public */,
       3,    0,  111,    2, 0x0a,    2 /* Public */,
       4,    0,  112,    2, 0x0a,    3 /* Public */,
       5,    0,  113,    2, 0x0a,    4 /* Public */,
       6,    1,  114,    2, 0x0a,    5 /* Public */,
       7,    1,  117,    2, 0x0a,    7 /* Public */,
       8,    0,  120,    2, 0x0a,    9 /* Public */,
       9,    0,  121,    2, 0x0a,   10 /* Public */,
      10,    0,  122,    2, 0x0a,   11 /* Public */,
      11,    0,  123,    2, 0x0a,   12 /* Public */,
      12,    0,  124,    2, 0x0a,   13 /* Public */,
      13,    0,  125,    2, 0x0a,   14 /* Public */,
      14,    0,  126,    2, 0x0a,   15 /* Public */,
      15,    0,  127,    2, 0x0a,   16 /* Public */,
      16,    0,  128,    2, 0x0a,   17 /* Public */,
      18,    0,  129,    2, 0x0a,   18 /* Public */,

 // slots: parameters
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void, QMetaType::QString,    2,
    QMetaType::Void, QMetaType::Bool,    2,
    QMetaType::QString,
    QMetaType::QString,
    QMetaType::QString,
    QMetaType::QString,
    QMetaType::QString,
    QMetaType::QString,
    QMetaType::QJsonValue,
    QMetaType::Bool,
    0x80000000 | 17,
    0x80000000 | 17,

       0        // eod
};

Q_CONSTINIT const QMetaObject TwitterWidget::staticMetaObject = { {
    QMetaObject::SuperData::link<QWidget::staticMetaObject>(),
    qt_meta_stringdata_ZN13TwitterWidgetE.offsetsAndSizes,
    qt_meta_data_ZN13TwitterWidgetE,
    qt_static_metacall,
    nullptr,
    qt_incomplete_metaTypeArray<qt_meta_tag_ZN13TwitterWidgetE_t,
        // Q_OBJECT / Q_GADGET
        QtPrivate::TypeAndForceComplete<TwitterWidget, std::true_type>,
        // method 'fetchTweet'
        QtPrivate::TypeAndForceComplete<void, std::false_type>,
        // method 'replyFinished'
        QtPrivate::TypeAndForceComplete<void, std::false_type>,
        // method 'picFinished'
        QtPrivate::TypeAndForceComplete<void, std::false_type>,
        // method 'mediaFinished'
        QtPrivate::TypeAndForceComplete<void, std::false_type>,
        // method 'setPath'
        QtPrivate::TypeAndForceComplete<void, std::false_type>,
        QtPrivate::TypeAndForceComplete<QString, std::false_type>,
        // method 'setEmbed'
        QtPrivate::TypeAndForceComplete<void, std::false_type>,
        QtPrivate::TypeAndForceComplete<bool, std::false_type>,
        // method 'getUsername'
        QtPrivate::TypeAndForceComplete<QString, std::false_type>,
        // method 'getTwitterName'
        QtPrivate::TypeAndForceComplete<QString, std::false_type>,
        // method 'getTweetText'
        QtPrivate::TypeAndForceComplete<QString, std::false_type>,
        // method 'getProfilePicFilename'
        QtPrivate::TypeAndForceComplete<QString, std::false_type>,
        // method 'getProfilePicPath'
        QtPrivate::TypeAndForceComplete<QString, std::false_type>,
        // method 'getDate'
        QtPrivate::TypeAndForceComplete<QString, std::false_type>,
        // method 'getJSON'
        QtPrivate::TypeAndForceComplete<QJsonValue, std::false_type>,
        // method 'isEmbed'
        QtPrivate::TypeAndForceComplete<bool, std::false_type>,
        // method 'getURLs'
        QtPrivate::TypeAndForceComplete<QVector<QMap<QString,QString> >, std::false_type>,
        // method 'getMedia'
        QtPrivate::TypeAndForceComplete<QVector<QMap<QString,QString> >, std::false_type>
    >,
    nullptr
} };

void TwitterWidget::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    auto *_t = static_cast<TwitterWidget *>(_o);
    if (_c == QMetaObject::InvokeMetaMethod) {
        switch (_id) {
        case 0: _t->fetchTweet(); break;
        case 1: _t->replyFinished(); break;
        case 2: _t->picFinished(); break;
        case 3: _t->mediaFinished(); break;
        case 4: _t->setPath((*reinterpret_cast< std::add_pointer_t<QString>>(_a[1]))); break;
        case 5: _t->setEmbed((*reinterpret_cast< std::add_pointer_t<bool>>(_a[1]))); break;
        case 6: { QString _r = _t->getUsername();
            if (_a[0]) *reinterpret_cast< QString*>(_a[0]) = std::move(_r); }  break;
        case 7: { QString _r = _t->getTwitterName();
            if (_a[0]) *reinterpret_cast< QString*>(_a[0]) = std::move(_r); }  break;
        case 8: { QString _r = _t->getTweetText();
            if (_a[0]) *reinterpret_cast< QString*>(_a[0]) = std::move(_r); }  break;
        case 9: { QString _r = _t->getProfilePicFilename();
            if (_a[0]) *reinterpret_cast< QString*>(_a[0]) = std::move(_r); }  break;
        case 10: { QString _r = _t->getProfilePicPath();
            if (_a[0]) *reinterpret_cast< QString*>(_a[0]) = std::move(_r); }  break;
        case 11: { QString _r = _t->getDate();
            if (_a[0]) *reinterpret_cast< QString*>(_a[0]) = std::move(_r); }  break;
        case 12: { QJsonValue _r = _t->getJSON();
            if (_a[0]) *reinterpret_cast< QJsonValue*>(_a[0]) = std::move(_r); }  break;
        case 13: { bool _r = _t->isEmbed();
            if (_a[0]) *reinterpret_cast< bool*>(_a[0]) = std::move(_r); }  break;
        case 14: { QList<QMap<QString,QString>> _r = _t->getURLs();
            if (_a[0]) *reinterpret_cast< QList<QMap<QString,QString>>*>(_a[0]) = std::move(_r); }  break;
        case 15: { QList<QMap<QString,QString>> _r = _t->getMedia();
            if (_a[0]) *reinterpret_cast< QList<QMap<QString,QString>>*>(_a[0]) = std::move(_r); }  break;
        default: ;
        }
    }
}

const QMetaObject *TwitterWidget::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *TwitterWidget::qt_metacast(const char *_clname)
{
    if (!_clname) return nullptr;
    if (!strcmp(_clname, qt_meta_stringdata_ZN13TwitterWidgetE.stringdata0))
        return static_cast<void*>(this);
    return QWidget::qt_metacast(_clname);
}

int TwitterWidget::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = QWidget::qt_metacall(_c, _id, _a);
    if (_id < 0)
        return _id;
    if (_c == QMetaObject::InvokeMetaMethod) {
        if (_id < 16)
            qt_static_metacall(this, _c, _id, _a);
        _id -= 16;
    }
    if (_c == QMetaObject::RegisterMethodArgumentMetaType) {
        if (_id < 16)
            *reinterpret_cast<QMetaType *>(_a[0]) = QMetaType();
        _id -= 16;
    }
    return _id;
}
QT_WARNING_POP
