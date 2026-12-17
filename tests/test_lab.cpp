#include "database.h"
#include "filters.h"
#include "graphics.h"
#include "countdelegate.h"
#include "mainwindow.h"
#include <QtTest>
#include <QtWidgets>
#include <QSqlQuery>
#include <QSqlTableModel>
#include <QTemporaryDir>
#if QT_VERSION >= QT_VERSION_CHECK(6, 3, 0)
#define EXPECT_THROW(expression, exception) QVERIFY_THROWS_EXCEPTION(exception, expression)
#else
#define EXPECT_THROW(expression, exception) QVERIFY_EXCEPTION_THROWN(expression, exception)
#endif

class LabTest : public QObject {
    Q_OBJECT
    static int scalar(Database &db,const QString &sql) {
        QSqlQuery q(db.connection()); if(!q.exec(sql) || !q.next())return -1; return q.value(0).toInt();
    }
private slots:
    void persistenceAndCascade() {
        QTemporaryDir dir; QVERIFY(dir.isValid()); auto path=dir.filePath("test.sqlite");
        qint64 a,b,c,d;
        {
            Database db(path);
            a=db.addShape(ShapeType::Ellipse,80,60,5,{10,20});
            b=db.addShape(ShapeType::Ellipse,80,60,5,{150,20});
            c=db.addShape(ShapeType::Rectangle,90,70,5,{10,180});
            d=db.addShape(ShapeType::Polygon,90,70,7,{150,180});
            db.addEdge(a,b); db.addEdge(a,c); db.addEdge(c,d); db.moveShape(a,{88,99});
            QCOMPARE(scalar(db,"SELECT type_count FROM shapes WHERE type=0 LIMIT 1"),2);
            QSqlQuery q(db.connection()); QVERIFY(q.exec(QString("SELECT links FROM shape_overview WHERE id=%1").arg(a))); QVERIFY(q.next());
            QCOMPARE(q.value(0).toString(),QString("%1, %2").arg(b).arg(c));
            EXPECT_THROW(db.addEdge(b,a),std::runtime_error);
            EXPECT_THROW(db.addEdge(a,a),std::runtime_error);
            EXPECT_THROW(db.addEdge(a,99999),std::runtime_error);
            EXPECT_THROW(db.addShape(ShapeType::Ellipse,-1,50,5,{}),std::runtime_error);
            QCOMPARE(db.edges().size(),3);
        }
        {
            Database db(path); QCOMPARE(db.shapes().size(),4); QCOMPARE(db.edges().size(),3);
            QCOMPARE(db.shapes().first().position,QPointF(88,99));
            QCOMPARE(db.shapes().last().sides,7);
            db.removeShapes({a}); QCOMPARE(db.shapes().size(),3); QCOMPARE(db.edges().size(),1);
            QCOMPARE(db.edges().first().first,c); QCOMPARE(db.edges().first().second,d);
            QCOMPARE(scalar(db,"SELECT type_count FROM shapes WHERE type=0 LIMIT 1"),1);
            db.removeShapes({b,c,d}); QVERIFY(db.shapes().isEmpty()); QVERIFY(db.edges().isEmpty());
        }
    }
    void filteringDoesNotDelete() {
        Database db(":memory:");
        for(int i=0;i<11;++i)db.addShape(ShapeType::Ellipse,60,40,5,{});
        for(int i=0;i<4;++i)db.addShape(ShapeType::Rectangle,60,40,5,{});
        db.addShape(ShapeType::Polygon,60,40,5,{});
        QSqlTableModel model(nullptr,db.connection()); model.setTable("shape_overview");
        model.setFilter(makeFilter("2, 4-6",0,11,11)); QVERIFY(model.select()); QCOMPARE(model.rowCount(),4);
        QCOMPARE(scalar(db,"SELECT COUNT(*) FROM shapes"),16);
        model.setFilter(makeFilter("",1,4,10)); QVERIFY(model.select()); QCOMPARE(model.rowCount(),4);
        model.setFilter(""); QVERIFY(model.select()); QCOMPARE(model.rowCount(),16);
        db.removeShapes({1}); QVERIFY(model.select());
        QCOMPARE(scalar(db,"SELECT MIN(type_count) FROM shapes WHERE type=0"),10);
        QCOMPARE(CountDelegate::iconCount(10),2);
    }
    void filterValidation() {
        for(const auto &s:QStringList{"1 OR 1=1","1; DROP TABLE shapes","4-1","0","1,","-3","9223372036854775808"})
            EXPECT_THROW(makeFilter(s,-1,0,0),std::invalid_argument);
        EXPECT_THROW(makeFilter("",-1,10,3),std::invalid_argument);
        EXPECT_THROW(makeFilter("",9,0,0),std::invalid_argument);
        QCOMPARE(makeFilter(" 2 , 5 - 8 ",-1,0,0),QString("(id BETWEEN 2 AND 2 OR id BETWEEN 5 AND 8)"));
    }
    void delegateThresholds() {
        QCOMPARE(CountDelegate::iconCount(0),0);
        QCOMPARE(CountDelegate::iconCount(1),1); QCOMPARE(CountDelegate::iconCount(3),1);
        QCOMPARE(CountDelegate::iconCount(4),2); QCOMPARE(CountDelegate::iconCount(10),2);
        QCOMPARE(CountDelegate::iconCount(11),3);
    }
    void edgeFollowsMovement() {
        QGraphicsScene scene;
        auto *a=createShapeItem({1,ShapeType::Ellipse,100,80,5,{0,0}});
        auto *b=createShapeItem({2,ShapeType::Polygon,100,80,6,{200,0}});
        scene.addItem(a);scene.addItem(b);auto *edge=new EdgeItem(a,b);scene.addItem(edge);
        QCOMPARE(edge->line().p1(),QPointF(50,40)); a->setPos(30,70);
        QCOMPARE(edge->line().p1(),QPointF(80,110)); QCOMPARE(edge->line().p2(),QPointF(250,40));
        delete edge;
    }
    void guiWorkflow() {
        QTemporaryDir dir; Database db(dir.filePath("ui.sqlite")); MainWindow w(db); w.show(); QTest::qWait(50);
        auto *type=w.findChild<QComboBox*>("shapeType"); auto *add=w.findChild<QPushButton*>("addShape");
        auto *scene=w.findChild<QGraphicsScene*>("scene"); auto *table=w.findChild<QTableView*>("shapeTable");
        QVERIFY(type && add && scene && table);
        for(int i=0;i<3;++i){type->setCurrentIndex(i);QTest::mouseClick(add,Qt::LeftButton);}
        QCOMPARE(db.shapes().size(),3); QCOMPARE(table->model()->rowCount(),3);
        scene->clearSelection(); for(auto *item:scene->items())if(auto *s=dynamic_cast<ShapeItem*>(item))if(s->id()<3)s->setSelected(true);
        auto *link=w.findChild<QPushButton*>("linkShapes"); QVERIFY(link->isEnabled()); QTest::mouseClick(link,Qt::LeftButton);
        QCOMPARE(db.edges().size(),1); QCOMPARE(table->selectionModel()->selectedRows().size(),2);
        w.findChild<QLineEdit*>("filterIds")->setText("1");
        QTest::mouseClick(w.findChild<QPushButton*>("applyFilter"),Qt::LeftButton);
        QCOMPARE(table->model()->rowCount(),1); QCOMPARE(db.shapes().size(),3); QCOMPARE(db.edges().size(),1);
        w.findChild<QLineEdit*>("filterIds")->setText("invalid");
        QTest::mouseClick(w.findChild<QPushButton*>("applyFilter"),Qt::LeftButton);
        QVERIFY(!w.findChild<QLabel*>("filterError")->isHidden()); QCOMPARE(table->model()->rowCount(),1);
        QTest::mouseClick(w.findChild<QPushButton*>("resetFilter"),Qt::LeftButton); QCOMPARE(table->model()->rowCount(),3);
        table->selectRow(0); QCOMPARE(scene->selectedItems().size(),1);
        QTimer::singleShot(50,[]{for(auto *widget:QApplication::topLevelWidgets())if(auto *box=qobject_cast<QMessageBox*>(widget))box->button(QMessageBox::Yes)->click();});
        QTest::mouseClick(w.findChild<QPushButton*>("removeShapes"),Qt::LeftButton);
        QCOMPARE(db.shapes().size(),2); QCOMPARE(db.edges().size(),0); QCOMPARE(table->model()->rowCount(),2);
    }
};
QTEST_MAIN(LabTest)
#include "test_lab.moc"
