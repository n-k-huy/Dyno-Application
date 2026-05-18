#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QPixmap>
#include "datastructure.h"
#include <QtSerialPort>
#include <QMessageBox>
#include "qnamespace.h"
#include "qcustomplot.h"
#include <QElapsedTimer>
#include <QFile>
#include <QDir>
#include <QTextStream>
#include <qcgaugewidget.h>
#include <QThread>
#include <QDialog>

QT_BEGIN_NAMESPACE
namespace Ui {
class MainWindow;
}
QT_END_NAMESPACE

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

signals:
    void Receive_Data(QByteArray buffer);


private slots:
    //Các slot của widget
    void on_PortConnect_clicked();
    void on_ResetPort_clicked();
    void on_Throttle_Slider_valueChanged(int value);
    void on_PortDisconnect_clicked();
    void on_Load_Level_valueChanged();
    void on_Read_Setup_Button_clicked();
    void on_Read_Default_Setup_Button_clicked();
    void on_Write_Setup_Button_clicked();
    void on_Zoom_Drag_Button_clicked();
    void on_Load_Button_clicked();
    void on_History_Data_Button_clicked();
    void on_Stream_Data_Button_clicked();
    void on_Realtime_Button_clicked();
    void on_speed_checked_clicked();
    void on_torque_checked_clicked();
    void on_voltage_checked_clicked();
    void on_current_checked_clicked();

    //Các slot tự tạo
    void Check_Alive();
    void Send_Alive();
    void Send_Realtime_Data_Request();
    void Read_Realtime_Data();
    void Check_Safe_After_Connect (uint8_t Status);
    void Check_Safe_Condition();
    void Plot_Realtime_Data();
    void Update_Setup();
    void Loading_Setup_Write();
    void Debug_Transmit_Data(QByteArray to_send);
    void Debug_Receive_Data(QByteArray buffer);

    void Log_Data();
    void Plot_History_Data_To_Graph();
    void Browse_Files();
    void on_Browse_Button_clicked();
    void on_Load_Data_Button_clicked();
    void on_play_timeline_button_clicked();
    void on_pause_timeline_button_clicked();
    void on_timing_sliderPressed();
    void on_timing_sliderReleased();
    void on_Search_Button_clicked();
    void on_slow_down_button_clicked();
    void on_speed_up_button_clicked();

private:
    Ui::MainWindow *ui;
    QImage img;
    QPixmap pixmap;
    QSerialPort * serialPort;
    QTimer * time_Alive;
    QTimer * time_Realtime_Data_Request;
    QTimer * time_Read_Realtime_Data;
    QTimer * time_Safe_Check;
    QTimer * time_Setup_Write;
    bool isReadSetupFromButton; // Biến để theo dõi nguồn gốc của Read_Setup
    QFile data_storing_file;
    QFile user_history_file;
    QFile plot_data_graph_file;
    QcNeedleItem *needle_speed;
    QcNeedleItem *needle_torque;
    bool isTestingStarted;
    EMA_Filter speed_filter;
    EMA_Filter torque_filter;
    double take_data_timer;
    QTimer *timeline_timer;
    bool loaded;
    int play_back_time_index;
    QCPItemLine *cursor;        // Line để theo dõi timeline
    QCPItemText *cursor_text;   // Text Cursor để theo dõi timeline
    // Lưu trữ dữ liệu đọc từ file gửi lên timeline
    QVector <double> speed_timeline;
    QVector <double> torque_timeline;
    QVector <double> motor_voltage_timeline;
    QVector <double> gen_voltage_timeline;
    QVector <double> motor_current_timeline;
    QVector <double> gen_current_timeline;
    QVector <double> times_data_timeline;

    //Class tự tạo
    DataStructure * DataFrame;

    //Các hàm tự tạo
    void Init_Gauge();
    void Init_Icon();
    void Init_Tab_Value();
    void Init_Data_Plot();
    void Port_List();
    void Read_Receive_Data();
    QString Byte_Array_To_Hex(const QByteArray &data);
    void Read_Setup();
    void Debug_User_History(const QString& display);
    int Find_Current_Position(const QVector <double>& data,const double& value);
    void Update_Value_Timeline(int index);
    void Update_Graph_Timeline(int index);
    long Mapping_Index_Timeline_To_Timeline_Slider(long value, long min_timeline_slider, long max_timeline_slider, long min_index, long max_index);
    long Mapping_Timeline_Slider_To_Index_Timeline(long value, long min_timeline_slider, long max_timeline_slider, long min_index, long max_index);
    void Update_Timeline_Slider(int index);
    void Run_Timeline();
};
#endif // MAINWINDOW_H
