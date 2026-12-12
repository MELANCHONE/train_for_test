#include <QtTest>
#include <QCheckBox>
#include <QLabel>
#include <QPushButton>
#include <QRadioButton>
#include <QScrollBar>
#include <QStackedWidget>
#include <QTextBrowser>
#include <QWheelEvent>
#include "mainwindow.h"

class MainWindowTest : public QObject {
    Q_OBJECT
private:
    void prepare(MainWindow &window, int type, int count) {
        window.currentType = type;
        window.questions.clear();
        window.trainingIndices.clear();
        window.wrongQuestionSummaries.clear();
        window.score = 0;
        window.currentIndex = 0;
        window.trainingFinished = false;
        for (int i = 0; i < count; ++i) {
            window.questions.append({QStringLiteral("复习题 %1：x < 2 & y > 1").arg(i + 1),
                                     {QStringLiteral("错误选项全文"), QStringLiteral("正确选项全文"),
                                      QStringLiteral("另一正确选项")},
                                     QStringLiteral("B"), QStringLiteral("解析 <b>应作为文字显示</b>")});
            window.trainingIndices.append(i);
        }
        window.pages->setCurrentWidget(window.quizPage);
        window.showCurrentQuestion();
        window.show();
        QCoreApplication::processEvents();
    }

private slots:
    void longReviewScrollsWithWheel() {
        MainWindow window;
        window.resize(800, 600);
        prepare(window, MainWindow::Single, 24);
        for (int i = 0; i < 24; ++i) {
            window.answerRadios.at(0)->setChecked(true);
            window.nextQuestion(); // Submit the wrong answer.
            window.nextQuestion(); // Advance, including finishing the final question.
        }
        QCoreApplication::processEvents();
        window.resize(800, 600);
        QCoreApplication::processEvents();
        QCOMPARE(window.height(), 600);
        QCOMPARE(window.pages->currentWidget(), window.summaryPage);
        QCOMPARE(window.wrongQuestionSummaries.size(), 24);
        const QString review = window.summaryBrowser->toPlainText();
        QVERIFY(review.contains(QStringLiteral("第 24 题")));
        QVERIFY(review.contains(QStringLiteral("选错的选项：A. 错误选项全文")));
        QVERIFY(review.contains(QStringLiteral("正确答案：B. 正确选项全文")));
        QVERIFY(review.contains(QStringLiteral("x < 2 & y > 1")));
        QVERIFY(review.contains(QStringLiteral("<b>应作为文字显示</b>")));
        auto *scroll = window.summaryBrowser->verticalScrollBar();
        QTRY_VERIFY(scroll->maximum() > 0);
        QCOMPARE(scroll->value(), 0);
        window.grab().save(QStringLiteral("review-summary-top.png"));
        QWidget *viewport = window.summaryBrowser->viewport();
        const QPoint center = viewport->rect().center();
        QWheelEvent wheel(QPointF(center), QPointF(viewport->mapToGlobal(center)),
                          QPoint(), QPoint(0, -120), Qt::NoButton, Qt::NoModifier,
                          Qt::NoScrollPhase, false);
        QCoreApplication::sendEvent(viewport, &wheel);
        QTRY_VERIFY(scroll->value() > 0);
        scroll->setValue(scroll->maximum());
        QCoreApplication::processEvents();
        window.grab().save(QStringLiteral("review-summary-bottom.png"));
        QVERIFY(window.summaryBrowser->isVisible());
        const auto buttons = window.summaryPage->findChildren<QPushButton *>();
        QCOMPARE(buttons.size(), 1);
        QVERIFY(window.summaryPage->rect().contains(buttons.first()->geometry()));
        QTest::mouseClick(buttons.first(), Qt::LeftButton);
        QCOMPARE(window.pages->currentWidget(), window.homePage);
    }

    void multipleChoiceShowsWrongAndMissingOptions() {
        MainWindow window;
        prepare(window, MainWindow::Multiple, 1);
        window.questions[0].answer = QStringLiteral("B,C");
        window.answerChecks.at(0)->setChecked(true);
        window.answerChecks.at(1)->setChecked(true);
        window.nextQuestion();
        window.nextQuestion();
        const QString review = window.summaryBrowser->toPlainText();
        QVERIFY(review.contains(QStringLiteral("你的答案：A. 错误选项全文；B. 正确选项全文")));
        QVERIFY(review.contains(QStringLiteral("选错的选项：A. 错误选项全文")));
        QVERIFY(review.contains(QStringLiteral("漏选的选项：C. 另一正确选项")));
        QVERIFY(review.contains(QStringLiteral("正确答案：B. 正确选项全文；C. 另一正确选项")));
        QCOMPARE(window.score, 0);
    }

    void missingOnlyIsReportedAccurately() {
        MainWindow window;
        prepare(window, MainWindow::Multiple, 1);
        window.questions[0].answer = QStringLiteral("B,C");
        window.answerChecks.at(1)->setChecked(true);
        window.nextQuestion();
        window.nextQuestion();
        const QString review = window.summaryBrowser->toPlainText();
        QVERIFY(review.contains(QStringLiteral("漏选的选项：C. 另一正确选项")));
        QVERIFY(!review.contains(QStringLiteral("选错的选项：")));
    }

    void judgeAndNewSessionSummary() {
        MainWindow window;
        prepare(window, MainWindow::Judge, 1);
        window.questions[0].answer = QStringLiteral("错误");
        window.questions[0].options = {QStringLiteral("正确"), QStringLiteral("错误")};
        window.answerRadios.at(0)->setChecked(true);
        window.nextQuestion();
        window.nextQuestion();
        QVERIFY(window.summaryBrowser->toPlainText().contains(QStringLiteral("正确答案：B. 错误")));
        prepare(window, MainWindow::Single, 1);
        window.answerRadios.at(1)->setChecked(true);
        window.nextQuestion();
        window.nextQuestion();
        QCOMPARE(window.score, 1);
        QVERIFY(window.summaryBrowser->toPlainText().contains(QStringLiteral("全部答对")));
        QVERIFY(!window.summaryBrowser->toPlainText().contains(QStringLiteral("选错的选项")));
        QCOMPARE(window.summaryBrowser->verticalScrollBar()->value(), 0);
    }

    void shortAnswerCompletionHasNoFalseScore() {
        MainWindow window;
        prepare(window, MainWindow::ShortAnswer, 1);
        window.nextQuestion();
        QCOMPARE(window.pages->currentWidget(), window.summaryPage);
        QVERIFY(window.summaryScoreLabel->text().contains(QStringLiteral("已完成 1 道简答题")));
        QVERIFY(!window.summaryScoreLabel->text().contains(QStringLiteral("得分")));
    }
};

QTEST_MAIN(MainWindowTest)
#include "review_test.moc"
