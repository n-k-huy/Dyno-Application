#include "mainwindow.h"
#include "ui_mainwindow.h"


//Biến xác nhận đã kết nối với thiết bị thành công (giá trị: 1)
uint8_t ConnectState = DISCONNECTED;

//Biến xác nhận tình trạng an toàn trước khi điều khiển mô hình
uint8_t SafeCondition = UNSAFE;


//////////////////////////////////////////////////////Các hàm khởi tạo, hủy//////////////////////////////////////////////////////////////////////

/**
 * @brief MainWindow::MainWindow: Hàm khởi tạo
 * @param parent
 */
MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
    , serialPort(nullptr)
    , time_Alive(nullptr)
    , time_Realtime_Data_Request(nullptr)
    , time_Read_Realtime_Data(nullptr)
    , time_Safe_Check(nullptr)
    , time_Setup_Write(nullptr)
    , data_storing_file("DATA_STORING.txt")
    , user_history_file("USER_HISTORY.txt")
    , plot_data_graph_file("PLOT_DATA_GRAPH.txt")
    , needle_speed(nullptr)
    , needle_torque(nullptr)
    , timeline_timer(nullptr)
    , cursor(nullptr)
    , cursor_text(nullptr)
    , DataFrame(nullptr)
{
    ui->setupUi(this);

    // Khởi tạo khi chưa test
    isTestingStarted = false;

    /**
     * Khởi tạo Object DataFrame
     */
    DataFrame = new DataStructure();

    /**
     * Khởi tạo các cổng để kết nối
     */
    serialPort = new QSerialPort(this);
    Port_List();

    /**
     * Tạo title cho UI
     */
    setWindowTitle("Test Bench Tool");

    /**
     * Thêm gauge cho các widget
     */
    Init_Gauge();

    /**
     * Thêm icon cho các widget
     */
    Init_Icon();

    /**
     * Khởi tạo các giá trị ban đầu trong các tab
     */
    Init_Tab_Value();

    /**
     * Khởi tạo các đồ thị
     */
    Init_Data_Plot();

    /**
     * Khởi tạo Timer kiểm tra duy trì kết nối theo định kỳ
     */
    time_Alive = new QTimer(this);
    time_Alive -> start(200);

    /**
     * Khởi tạo Timer gửi yêu cầu real-time data theo định kỳ
     */
    time_Realtime_Data_Request = new QTimer(this);
    time_Realtime_Data_Request -> start(20);

    /**
     * Khởi tạo Timer vẽ đồ thị dữ liệu real-time theo định kỳ
     */
    time_Read_Realtime_Data = new QTimer(this);
    time_Read_Realtime_Data -> start(0);

    isReadSetupFromButton = false; // Đặt trạng thái cho lệnh từ nút

    /**
     * Khởi tạo Timer cho tab timeline chạy định kỳ
     */
    timeline_timer = new QTimer(this);

    play_back_time_index = 0;
    loaded = false;

    /**
     * Khởi tạo Hàng và cột, dữ liệu cho bảng dữ liệu
     */
    ui->Table_data->setRowCount(1);
    ui->Table_data->setColumnCount(10);

    // Cài đặt tên và file (để lưu trữ) trên bảng
    ui->Table_data->setItem(0, 0, new QTableWidgetItem(QString("Dyno Text")));
    ui->Table_data->setItem(0, 1, new QTableWidgetItem(QString("DATA_STORING")));
    ui->Table_data->setItem(0, 2, new QTableWidgetItem());
    ui->Table_data->setItem(0, 3, new QTableWidgetItem());
    ui->Table_data->setItem(0, 4, new QTableWidgetItem());
    ui->Table_data->setItem(0, 5, new QTableWidgetItem());
    ui->Table_data->setItem(0, 6, new QTableWidgetItem());
    ui->Table_data->setItem(0, 7, new QTableWidgetItem());
    ui->Table_data->setItem(0, 8, new QTableWidgetItem());

    // Mở các file để thực hiện lưu trữ dữ liệu

    /*
     * FILE USER_HISTORY để lưu trữ lịch sử tương tác của người dùng
     */
    user_history_file.open(QIODevice::WriteOnly | QIODevice::Append);
    if (user_history_file.isOpen())
    {
        ui->UserHistory->append("USER HISTORY FILE OPENS\n");
        ui->UserHistory->append("START STORING...\n");
    }

    /*
     * FILE DATA_STORING để lưu trữ dữ liệu kiểm nghiệm theo thời gian thực
     */
    // Kiểm tra nếu file có đang mở ở chế độ khác không
    if (data_storing_file.isOpen())
        data_storing_file.close();

    // Mở file chế độ ghi để ghi dữ liệu vào file
    data_storing_file.open(QIODevice::Append | QIODevice::WriteOnly);

    /**
     * Khởi tạo các Signal & Slot
     */
    //Signal & Slot kiểm tra Alive STM32 vs UI
    connect(time_Alive, &QTimer::timeout, this, &MainWindow::Check_Alive);
    //Signal & Slot gửi yêu cầu real-time data theo chu kỳ
    connect(time_Realtime_Data_Request, &QTimer::timeout, this, &MainWindow::Send_Realtime_Data_Request);
    //Signal & Slot plot real-time data lên đồ thị theo chu kỳ
    connect(time_Read_Realtime_Data, &QTimer::timeout, this, &MainWindow::Plot_Realtime_Data);

    //Signal & Slot kiểm tra tình trạng kết nối STM32 vs UI
    connect(DataFrame, &DataStructure::Check_Status, this, &MainWindow::Check_Safe_After_Connect);
    //Signal & Slot gửi tín hiệu Alive STM32 vs UI
    connect(DataFrame, &DataStructure::Send_Alive, this, &MainWindow::Send_Alive);
    //Signal & Slot đọc real-time data từ STM32
    connect(DataFrame, &DataStructure::Check_Realtime_Data, this, &MainWindow::Read_Realtime_Data);
    //Signal & Slot update các giá trị setup STM32 lên UI
    connect(DataFrame, &DataStructure::Update_Setup, this, &MainWindow::Update_Setup);
    //Signal & Slot ...
    connect(DataFrame, &DataStructure::Debug_Transmit_Data, this, &MainWindow::Debug_Transmit_Data);
    //Signal & Slot ...
    connect(this, &MainWindow::Receive_Data, this, &MainWindow::Debug_Receive_Data);

    connect(time_Read_Realtime_Data, &QTimer::timeout, this, &MainWindow::Log_Data);
    connect(timeline_timer, &QTimer::timeout, this, &MainWindow::Run_Timeline);
}

/**
 * @brief MainWindow::~MainWindow: Hàm hủy
 */
MainWindow::~MainWindow()
{
    /**
     * Xóa các cấp phát động
     */

    //Xóa UI
    delete ui;

    //Xóa Serial Port
    serialPort -> close();
    delete serialPort;

    //Xóa các Timer
    time_Alive->stop();
    time_Realtime_Data_Request->stop();
    time_Read_Realtime_Data->stop();
    delete time_Alive;
    delete time_Realtime_Data_Request;
    delete time_Read_Realtime_Data;

    // Xóa toàn bộ item trong bảng
    ui->Table_data->clearContents();

    //Xóa Object DataFrame
    delete DataFrame;

    // Đóng file
    data_storing_file.close();
    user_history_file.close();
    plot_data_graph_file.close();

    // Xóa gauge
    delete needle_speed;
    delete needle_torque;

    // Xóa Cursor
    delete cursor;
    delete cursor_text;
}


/**
 * @brief MainWindow::Init_Icon: Hàm add icon cho các widget
 */
void MainWindow::Init_Icon()
{
    /**
     * Add icon for logo
     */
    img.load(":/new/icon/Logo_white.png");
    pixmap = QPixmap::fromImage(img).scaled(300, 100);
    ui -> Logo_Label -> setPixmap(pixmap);

    /**
     * Add icon for Window
     */
    img.load(":/new/icon/Logo.png");
    pixmap = QPixmap::fromImage(img).scaled(48, 48);
    setWindowIcon(QIcon(pixmap));

    /**
     * Add icon for Connection tab
     */
    // img.load(":/new/icon/reload_icon.png");
    // pixmap = QPixmap::fromImage(img).scaled(32, 32);
    // ui -> ResetPort -> setIcon(QIcon(pixmap));

    /**
     * Add icon for Setup tab
     */
    // img.load(":/new/icon/write.png");
    // pixmap = QPixmap::fromImage(img).scaled(41, 41);
    // ui -> Write_Setup_Button -> setIcon(QIcon(pixmap));

    // img.load(":/new/icon/read.png");
    // pixmap = QPixmap::fromImage(img).scaled(41, 41);
    // ui -> Read_Setup_Button -> setIcon(QIcon(pixmap));

    // img.load(":/new/icon/read.png");
    // pixmap = QPixmap::fromImage(img).scaled(41, 41);
    // ui -> Read_Default_Setup_Button -> setIcon(QIcon(pixmap));

    /**
     * Add icon for Control browser
     */
    img.load(":/new/icon/Speedometer_bluesky.png");
    pixmap = QPixmap::fromImage(img).scaled(100, 100);
    ui -> Throttle_Label -> setPixmap(pixmap);

    img.load(":/new/icon/load_level_border.png");
    pixmap = QPixmap::fromImage(img).scaled(100, 100);
    ui -> Load_Label -> setPixmap(pixmap);

    /**
     * Add icon for Condition browser
     */
    img.load(":/new/icon/unsafe_red.png");
    pixmap = QPixmap::fromImage(img).scaled(30, 30);
    ui -> SafeCondition_Label -> setPixmap(pixmap);
    // ui -> SafeCondition_Text -> setStyleSheet("background-color: rgb(255, 0, 0);");

    img.load(":/new/icon/disconnect.png");
    pixmap = QPixmap::fromImage(img).scaled(30, 30);
    ui -> Connection_Label -> setPixmap(pixmap);
    // ui -> Connect_Status_Text -> setStyleSheet("background-color: rgb(255, 0, 0);");

    img.load(":/new/icon/file.png");
    pixmap = QPixmap::fromImage(img).scaled(80, 80);
    ui -> file -> setPixmap(pixmap);

    img.load(":/new/icon/folder.png");
    pixmap = QPixmap::fromImage(img).scaled(80, 80);
    ui -> folder -> setPixmap(pixmap);

    img.load(":/new/icon/sort_az.png");
    pixmap = QPixmap::fromImage(img).scaled(80, 80);
    ui -> sort_az -> setPixmap(pixmap);

    img.load(":/new/icon/bin.png");
    pixmap = QPixmap::fromImage(img).scaled(80, 80);
    ui -> bin -> setPixmap(pixmap);

    img.load(":/new/icon/settings_silver.png");
    pixmap = QPixmap::fromImage(img).scaled(100, 100);
    ui -> graph_tab_logo -> setPixmap(pixmap);
    ui->graph_tab_logo->setAlignment(Qt::AlignCenter);

    img.load(":/new/icon/aml_logo_scale_181.jpg");
    pixmap = QPixmap::fromImage(img).scaled(181, 63);
    ui -> graph_tab_logo_aml -> setPixmap(pixmap);

    img.load(":/new/icon/aml_logo_scale_427.jpg");
    pixmap = QPixmap::fromImage(img).scaled(427, 150);
    ui -> logo_aml_debug_tab -> setPixmap(pixmap);
}


/**
 * @brief MainWindow::Init_Tab_Value: Hàm khởi tạo các giá trị ban đầu cho các Tab
 */
void MainWindow::Init_Tab_Value()
{
    /**
     * Khởi tạo giới hạn cho slider
     */
    ui -> Throttle_Slider -> setMaximum((int)(DataFrame -> ThrottleHighProtectValue * 4095 / 3));
    ui -> Throttle_Slider -> setMinimum((int)(DataFrame -> ThrottleLowProtectValue * 4095 / 3));
    ui -> textEdit -> setText(QString::number(ui -> Throttle_Slider -> value()) + " %");

    /**
     * Khởi tạo giới hạn cho các mức tải
     */
    ui -> Load_Level->setMaximum(4);
    ui -> Load_Level->setMinimum(1);

    /**
     * Khởi tạo các thông số ban đầu trong tab Setup
     */
    //Sensor parameters
    ui -> Speed_Disc_Value -> setValue(0);
    ui -> Current_Sensitivity_Value -> setValue(0.00);
    ui -> Torque_Sensitivity_Value -> setValue(0.00);
    //Throttle voltage setting
    ui -> Throttle_Low_Protect_Value  -> setValue(0.00);
    ui -> Throttle_High_Protect_Value -> setValue(0.00);
    //Progress Bar
    ui -> progressBar -> setValue(0);

    /**
     * Khởi tạo các thông số ban đầu trong tab Display
     */

    // Khởi tạo giá trị ban đầu
    ui->speed_text->setText("0");
    ui->torque_text->setText("0");
    ui->motor_voltage_text->setText("0.00");
    ui->generator_voltage_text->setText("0.00");
    ui->motor_current_text->setText("0.00");
    ui->generator_current_text->setText("0.00");

    /**
     * Khởi tạo các thông số ban đầu trong tab Timeline
     */

    // Khởi tạo giá trị ban đầu
    ui->speed_text_timeline->setText("0");
    ui->torque_text_timeline->setText("0");
    ui->driver_vol_text_timeline->setText("0.00");
    ui->gen_vol_text_timeline->setText("0.00");
    ui->motor_cur_text_timeline->setText("0.00");
    ui->gen_cur_text_timeline->setText("0.00");
}


/**
 * @brief MainWindow::Init_Data_Plot: Hàm khởi tạo các đồ thị
 */
void MainWindow::Init_Data_Plot()
{
    // /**
    //  * KHỞI TẠO ĐỒ THỊ VOLTAGE
    //  */
    // //Khởi tạo voltage motor
    // ui->Voltage_Plot->addGraph(ui->Voltage_Plot->xAxis, ui->Voltage_Plot->yAxis);
    // ui->Voltage_Plot->graph(0)->setPen(QPen(Qt::green));
    // ui->Voltage_Plot->graph(0)->setName("Motor Voltage (V)");
    // //Khởi tạo current generator
    // ui->Voltage_Plot->addGraph(ui->Voltage_Plot->xAxis, ui->Voltage_Plot->yAxis);
    // ui->Voltage_Plot->graph(1)->setPen(QPen(Qt::blue));
    // ui->Voltage_Plot->graph(1)->setName("Generator Voltage (V)");
    // ui->Voltage_Plot->xAxis->setLabel("Time (s)");
    // ui->Voltage_Plot->yAxis->setLabel("Voltage (V)");
    // ui->Voltage_Plot->yAxis->setRange(-20, 130);
    // ui->Voltage_Plot->legend->setVisible(true); // Hiển thị legend

    // /**
    //  * KHỞI TẠO ĐỒ THỊ CURRENT
    //  */
    // //Khởi tạo current motor
    // ui->Current_Plot->addGraph(ui->Current_Plot->xAxis, ui->Current_Plot->yAxis);
    // ui->Current_Plot->graph(0)->setPen(QPen(Qt::green));
    // ui->Current_Plot->graph(0)->setName("Motor Current (A)");
    // //Khởi tạo current generator
    // ui->Current_Plot->addGraph(ui->Current_Plot->xAxis, ui->Current_Plot->yAxis);
    // ui->Current_Plot->graph(1)->setPen(QPen(Qt::blue));
    // ui->Current_Plot->graph(1)->setName("Generator Current (A)");
    // ui->Current_Plot->xAxis->setLabel("Time (s)");
    // ui->Current_Plot->yAxis->setLabel("Current (A)");
    // ui->Current_Plot->yAxis->setRange(-20, 130);
    // ui->Current_Plot->legend->setVisible(true); // Hiển thị legend

    // /**
    //  * KHỞI TẠO ĐỒ THỊ TORQUE
    //  */
    // ui->Torque_Plot->addGraph(ui->Torque_Plot->xAxis, ui->Torque_Plot->yAxis);
    // ui->Torque_Plot->graph(0)->setPen(QPen(Qt::red));
    // ui->Torque_Plot->graph(0)->setName("Torque (N.m)");
    // ui->Torque_Plot->xAxis->setLabel("Time (s)");
    // ui->Torque_Plot->yAxis->setLabel("Torque (N.m)");
    // ui->Torque_Plot->yAxis->setRange(0, 150);
    // ui->Torque_Plot->legend->setVisible(true); // Hiển thị legend

    // /**
    //  * KHỞI TẠO ĐỒ THỊ SPEED
    //  */
    // ui->RPM_Plot->addGraph(ui->RPM_Plot->xAxis, ui->RPM_Plot->yAxis);
    // ui->RPM_Plot->graph(0)->setPen(QPen(Qt::blue));
    // ui->RPM_Plot->graph(0)->setName("Speed (RPM)");
    // ui->RPM_Plot->xAxis->setLabel("Time (s)");
    // ui->RPM_Plot->yAxis->setLabel("Speed (RPM)");
    // ui->RPM_Plot->yAxis->setRange(0, 1000);
    // ui->RPM_Plot->legend->setVisible(true); // Hiển thị legend

    // /**
    //  * Set layout lúc khởi tạo cho các đồ thị
    //  */
    // ui->Voltage_Plot->axisRect()->insetLayout()->setInsetAlignment(0, Qt::AlignRight|Qt::AlignBottom);
    // ui->Current_Plot->axisRect()->insetLayout()->setInsetAlignment(0, Qt::AlignRight|Qt::AlignBottom);
    // ui->Torque_Plot->axisRect()->insetLayout()->setInsetAlignment(0, Qt::AlignRight|Qt::AlignBottom);
    // ui->RPM_Plot->axisRect()->insetLayout()->setInsetAlignment(0, Qt::AlignRight|Qt::AlignBottom);

    // 0: SPEED - brown
    // 1: TORQUE - orange
    // 2: MOTOR VOLTAGE - blue line
    // 3: GENERATOR VOLTAGE - green line
    // 4: MOTOR CURRENT - blue dashline
    // 5: GENERATOR CURRENT - green dashline
    // 6 - 11: HISTORY DATA - yellow

    /**
     * KHỞI TẠO CHUNG CHO 6 ĐỒ THỊ TAB GRAPH
     */
    ui->graph_screen->xAxis->setLabel("Time (s)");                  // Đặt tên cho trục X
    ui->graph_screen->yAxis->setRange(0, 1000);                     // Đặt range cho trục Y trái
    // ui->graph_screen->yAxis2->setVisible(true);                     // Hiển thị trục Y phải
    // ui->graph_screen->yAxis2->setRange(-20, 130);                   // Đặt range cho trục Y phải
    ui->graph_screen->legend->setVisible(true);                     // Hiển thị bảng chú giải
    ui->graph_screen->axisRect()->insetLayout()->setInsetAlignment(0, Qt::AlignBottom | Qt::AlignRight);        // Vị trí đặt bảng chú giải

    /**
     * KHỞI TẠO ĐỒ THỊ SPEED
     */
    ui->graph_screen->addGraph();                                               // Tạo đồ thị mới
    ui->graph_screen->graph(0)->setPen(QPen(QColorConstants::Svg::darkgray));      // Tạo màu cho đường đồ thị
    ui->graph_screen->graph(0)->setName("Speed (RPM)");                         // Tên chú giải cho đường đồ thị

    /**
     * KHỞI TẠO ĐỒ THỊ TORQUE
     */
    ui->graph_screen->addGraph();
    ui->graph_screen->graph(1)->setPen(QPen(QColorConstants::Svg::orange));
    ui->graph_screen->graph(1)->setName("Torque (Nm)");

    /**
     * KHỞI TẠO ĐỒ THỊ MOTOR VOLTAGE
     */
    ui->graph_screen->addGraph();
    ui->graph_screen->graph(2)->setPen(QPen(QColorConstants::Svg::blue));
    ui->graph_screen->graph(2)->setName("Motor Voltage (V)");

    /**
     * KHỞI TẠO ĐỒ THỊ GENERATOR VOLTAGE
     */
    ui->graph_screen->addGraph();
    ui->graph_screen->graph(3)->setPen(QPen(QColorConstants::Svg::green));
    ui->graph_screen->graph(3)->setName("Generator Voltage (V)");

    /**
     * KHỞI TẠO ĐỒ THỊ MOTOR CURRENT
     */
    ui->graph_screen->addGraph();
    QPen motor_current_line_color;
    motor_current_line_color.setColor(Qt::blue);
    motor_current_line_color.setStyle(Qt::DashLine);          // Phân biệt với motor voltage
    ui->graph_screen->graph(4)->setPen(motor_current_line_color);
    ui->graph_screen->graph(4)->setName("Motor Current (A)");

    /**
     * KHỞI TẠO ĐỒ THỊ GENERATOR CURRENT
     */
    ui->graph_screen->addGraph();
    QPen gen_current_line_color;
    gen_current_line_color.setColor(Qt::green);
    gen_current_line_color.setStyle(Qt::DashLine);
    ui->graph_screen->graph(5)->setPen(gen_current_line_color);
    ui->graph_screen->graph(5)->setName("Generator Current (A)");

    // KHỞI TẠO HISTORY GRAPH
    /**
     * KHỞI TẠO ĐỒ THỊ SPEED HISTORY
     */
    ui->graph_screen->addGraph();
    ui->graph_screen->graph(6)->setPen(QPen(QColorConstants::Svg::darkred));
    ui->graph_screen->graph(6)->setName("History Data");

    /**
     * KHỞI TẠO ĐỒ THỊ TORQUE HISTORY
     */
    ui->graph_screen->addGraph();
    ui->graph_screen->graph(7)->setPen(QPen(QColorConstants::Svg::darkred));

    /**
     * KHỞI TẠO ĐỒ THỊ MOTOR VOLTAGE HISTORY
     */
    ui->graph_screen->addGraph();
    ui->graph_screen->graph(8)->setPen(QPen(QColorConstants::Svg::darkred));

    /**
     * KHỞI TẠO ĐỒ THỊ GENERATOR VOLTAGE HISTORY
     */
    ui->graph_screen->addGraph();
    ui->graph_screen->graph(9)->setPen(QPen(QColorConstants::Svg::darkred));

    /**
     * KHỞI TẠO ĐỒ THỊ MOTOR CURRENT HISTORY
     */
    ui->graph_screen->addGraph();
    ui->graph_screen->graph(10)->setPen(QPen(QColorConstants::Svg::darkred));

    /**
     * KHỞI TẠO ĐỒ THỊ GENERATOR CURRENT HISTORY
     */
    ui->graph_screen->addGraph();
    ui->graph_screen->graph(11)->setPen(QPen(QColorConstants::Svg::darkred));

    // Bỏ chủ giải 5 đường history data
    for (int index = 7; index < ui->graph_screen->graphCount(); index++)
        ui->graph_screen->graph(index)->removeFromLegend();

    // KHỞI TẠO ĐỒ THỊ CHO TAB TIMELINE
    ui->graph_timeline->xAxis->setLabel("Time (s)");
    ui->graph_timeline->yAxis->setRange(0, 1000);
    ui->graph_timeline->legend->setVisible(true);
    ui->graph_timeline->axisRect()->insetLayout()->setInsetAlignment(0, Qt::AlignTop | Qt::AlignLeft);

    /**
     * KHỞI TẠO ĐỒ THỊ SPEED
     */
    ui->graph_timeline->addGraph();                                               // Tạo đồ thị mới
    ui->graph_timeline->graph(0)->setPen(QPen(QColorConstants::Svg::darkgray));      // Tạo màu cho đường đồ thị
    ui->graph_timeline->graph(0)->setName("Speed (RPM)");                         // Tên chú giải cho đường đồ thị

    /**
     * KHỞI TẠO ĐỒ THỊ TORQUE
     */
    ui->graph_timeline->addGraph();
    ui->graph_timeline->graph(1)->setPen(QPen(QColorConstants::Svg::orange));
    ui->graph_timeline->graph(1)->setName("Torque (Nm)");

    /**
     * KHỞI TẠO ĐỒ THỊ MOTOR VOLTAGE
     */
    ui->graph_timeline->addGraph();
    ui->graph_timeline->graph(2)->setPen(QPen(QColorConstants::Svg::blue));
    ui->graph_timeline->graph(2)->setName("Motor Voltage (V)");

    /**
     * KHỞI TẠO ĐỒ THỊ GENERATOR VOLTAGE
     */
    ui->graph_timeline->addGraph();
    ui->graph_timeline->graph(3)->setPen(QPen(QColorConstants::Svg::green));
    ui->graph_timeline->graph(3)->setName("Generator Voltage (V)");

    /**
     * KHỞI TẠO ĐỒ THỊ MOTOR CURRENT
     */
    ui->graph_timeline->addGraph();
    QPen motor_curr_timeline_color;
    motor_curr_timeline_color.setColor(Qt::blue);
    motor_curr_timeline_color.setStyle(Qt::DashLine);          // Phân biệt với motor voltage
    ui->graph_timeline->graph(4)->setPen(motor_curr_timeline_color);
    ui->graph_timeline->graph(4)->setName("Motor Current (A)");

    /**
     * KHỞI TẠO ĐỒ THỊ GENERATOR CURRENT
     */
    ui->graph_timeline->addGraph();
    QPen gen_curr_timeline_color;
    gen_curr_timeline_color.setColor(Qt::green);
    gen_curr_timeline_color.setStyle(Qt::DashLine);
    ui->graph_timeline->graph(5)->setPen(gen_curr_timeline_color);
    ui->graph_timeline->graph(5)->setName("Generator Current (A)");

    /**
     * KHỞI TẠO CURSOR ĐỂ THEO DÕI
     */
    cursor = new QCPItemLine(ui->graph_timeline);
    // Cài đặt hệ trục cho cursor
    cursor->setClipToAxisRect(true);
    cursor->start->setAxes(ui->graph_timeline->xAxis, ui->graph_timeline->yAxis);
    cursor->start->setType(QCPItemPosition::ptPlotCoords);
    cursor->end->setAxes(ui->graph_timeline->xAxis, ui->graph_timeline->yAxis);
    cursor->end->setType(QCPItemPosition::ptPlotCoords);
    // Cài đặt màu line
    cursor->setPen(QPen(Qt::red, 1));

    // Cài đặt text hiển thị cho cursor
    cursor_text = new QCPItemText(ui->graph_timeline);
    cursor_text->setPositionAlignment(Qt::AlignRight);
    cursor_text->position->setType(QCPItemPosition::ptPlotCoords);
    cursor_text->setFont(QFont(font().family(), 8));
    cursor_text->setColor(Qt::black);
    cursor_text->setPen(Qt::NoPen);
    cursor_text->setBrush(Qt::NoBrush);
}


//////////////////////////////////////////////////////Các hàm kết nối của tab "Connection"//////////////////////////////////////////////////////////////////////

/**
 * @brief MainWindow::Port_List: Hàm kiểm tra các port để kết nối
 */
void MainWindow::Port_List()
{
    ui->PortList->clear();

    //Tìm các Serial Port khả dụng
    foreach (auto &port, QSerialPortInfo::availablePorts())
    {
        ui->PortList->addItem(port.portName());
    }

}


/**
 * @brief MainWindow::on_ResetPort_clicked: Hàm reset Serial Port
 */
void MainWindow::on_ResetPort_clicked()
{
    Port_List();

    // Log lên User History
    Debug_User_History("RESET BUTTON CLICKED");
}


/**
 * @brief MainWindow::on_PortConnect_clicked: Hàm kết nối UI với MCU
 */
void MainWindow::on_PortConnect_clicked()
{
    //Nếu đã có cổng serial thì đóng cổng trước
    if(serialPort != nullptr)
    {
        serialPort->close();
        delete serialPort;
    }

    //Cấu hình cổng serial port
    serialPort = new QSerialPort(this);
    serialPort->setPortName(ui->PortList->currentText());
    serialPort->setBaudRate(QSerialPort::Baud115200);
    serialPort->setDataBits(QSerialPort::Data8);
    serialPort->setParity(QSerialPort::NoParity);
    serialPort->setStopBits(QSerialPort::OneStop);
    serialPort->setFlowControl(QSerialPort::NoFlowControl);

    //Mở cổng
    if (serialPort->open(QIODevice::ReadWrite))
    {
        //Gửi 1 khung xác nhận kết nối
        QByteArray Connect = DataFrame -> Request_Connect();
        serialPort->write(Connect);

        // Bắt đầu timer lưu dữ liệu
        take_data_timer = 0.000;

        // qDebug() << "Go here";
        //Khởi tạo Signal & Slot đọc dữ liệu nhận về qua Serial Port
        connect(serialPort, &QSerialPort::readyRead, this, &MainWindow::Read_Receive_Data);

        // Bắt đầu test
        isTestingStarted = true;

        //Hiển thị Messsage Box "Kết nối thành công"
        QMessageBox::information(this, "Connection", "Connect successfully");
        ui -> Connect_Status_Text ->setText("Connected");

        //Update icon cho connection label
        img.load(":/new/icon/connected_green.png");
        pixmap = QPixmap::fromImage(img).scaled(30, 30);
        ui -> Connection_Label -> setPixmap(pixmap);
        // ui -> Connect_Status_Text -> setStyleSheet("background-color: rgb(85, 255, 0);");
    }
    else
    {
        //Hiển thị Messsage Box "Kết nối thành công"
        QMessageBox::information(this, "Connection", "Unable to connect");
        ui -> Connect_Status_Text ->setText("Disconnected!");

        //Update icon cho connection label
        img.load(":/new/icon/disconnect.png");
        pixmap = QPixmap::fromImage(img).scaled(30, 30);
        ui -> Connection_Label -> setPixmap(pixmap);
    }

    // Log lên User History
    Debug_User_History("CONNECT BUTTON CLICKED");
}

/**
 * @brief MainWindow::on_PortDisconnect_clicked: Hàm nagt81 kết nối STM32 vs UI
 */
void MainWindow::on_PortDisconnect_clicked()
{
    if (serialPort && serialPort->isOpen()) // Kiểm tra serialPort tồn tại và đang mở
    {
        // Gửi khung ngắt kết nối
        QByteArray Disconnect = DataFrame->Request_Disconnect();
        serialPort->write(Disconnect);

        // Đảm bảo dữ liệu được gửi hết trước khi đóng cổng Serial Port
        serialPort->flush();
        serialPort->waitForBytesWritten(100); // Đợi tối đa 100ms
    }

    // Sau khi kết thúc testing (hoặc gián đoạn đột ngột) thì lưu dữ liệu lại
    qDebug() << "value inTestingStarted in disconnect" << isTestingStarted;
    if (isTestingStarted)
    {
        data_storing_file.close();
        plot_data_graph_file.remove();
        data_storing_file.copy("PLOT_DATA_GRAPH.txt");
        isTestingStarted = false;
    }

    // Cập nhật trạng thái và giao diện
    ConnectState = DISCONNECTED;
    SafeCondition = UNSAFE;
    ui->Connect_Status_Text->setText("Disconnected!");
    ui->SafeCondition_Text->setText("Unsafe!");

    // Update icon cho connection label
    img.load(":/new/icon/disconnect.png");
    pixmap = QPixmap::fromImage(img).scaled(30, 30);
    ui->Connection_Label->setPixmap(pixmap);
    // ui -> Connect_Status_Text -> setStyleSheet("background-color: rgb(255, 0, 0);");

    // Update icon cho condition label
    img.load(":/new/icon/unsafe_red.png");
    pixmap = QPixmap::fromImage(img).scaled(30, 30);
    ui->SafeCondition_Label->setPixmap(pixmap);
    // ui -> SafeCondition_Text -> setStyleSheet("background-color: rgb(255, 0, 0);");

    // Log lên User History
    Debug_User_History("DISCONNECT BUTTON CLICKED");

    // Đóng cổng serial nếu nó đang mở
    if (serialPort && serialPort->isOpen())
    {
        serialPort->close();
    }
}

//////////////////////////////////////////////////////Các hàm kiểm tra, duy trì kết nôi với SM32/////////////////////////////////////////////////////////////////

/**
 * @brief MainWindow::Check_Safe_After_Connect: Kiểm tra điều kiện an toàn ngay sau khi kết nối STM32 vs UI (Tay ga về 0, tắt tải, mức tải về 1)
 * @param Status
 */
void MainWindow::Check_Safe_After_Connect (uint8_t Status)
{
    //Lấy thông tin "Tình trạng kết nối STM32 vs UI"
    ConnectState = Status;

    //Kiểm tra đã kết nối STM32 với UI chưa?
    if(Status == CONNECTED)
    {
        // //Update icon cho connection label
        // img.load(":/new/icon/connected.png");
        // pixmap = QPixmap::fromImage(img).scaled(32, 32);
        // ui -> Connection_Label -> setPixmap(pixmap);
        // ui -> Connect_Status_Text -> setStyleSheet("background-color: rgb(85, 255, 0);");

        //Kiểm tra các tính năng điều khiển đã vê trạng thái an toàn chưa
        if(ui -> Throttle_Slider -> value() == (int)(DataFrame -> ThrottleLowProtectValue * 4095 / 3) &&
           ui -> Load_Button -> checkState() == 0 &&
           ui -> Load_Level -> value() == 1)
        {
            //Label Safe Condition hiển thị trạng thái an toàn
            SafeCondition = SAFE;
            ui -> SafeCondition_Text -> setText("Safe");

            //Update icon cho condition label
            img.load(":/new/icon/safe_green.png");
            pixmap = QPixmap::fromImage(img).scaled(30, 30);
            ui -> SafeCondition_Label -> setPixmap(pixmap);
            // ui -> SafeCondition_Text -> setStyleSheet("background-color: rgb(85, 255, 0);");

            //Lấy giá trị điện áp bảo vệ cao/thấp của tay ga
            isReadSetupFromButton = false; // Đặt trạng thái cho lệnh tự động
            Read_Setup();

            // qDebug() << "Jump to safe";
        }
        else
        {
            // Đưa các giá trị điều khiển về mức an toàn
            ui->Throttle_Slider->setValue((int)(DataFrame -> ThrottleLowProtectValue * 4095 / 3));
            ui->Load_Button->setCheckState(Qt::Unchecked);
            ui->Load_Level->setValue(1);

            //Label Safe Condition hiển thị trạng thái không an toàn
            SafeCondition = UNSAFE;
            ui -> SafeCondition_Text -> setText("Unsafe!");

            //Update icon cho condition label
            img.load(":/new/icon/unsafe_red.png");
            pixmap = QPixmap::fromImage(img).scaled(30, 30);
            ui -> SafeCondition_Label -> setPixmap(pixmap);

            /**
             * Khởi tạo Timer kiểm tra độ an toàn trước khi sử dụng UI (Kiểm tra theo định kỳ cho tới khi các thông số điều khiển về mức an toàn
             * mới bắt đầu cho phép sử dụng các thông số điều khiển đó trên UI)
            */
            time_Safe_Check = new QTimer(this);
            time_Safe_Check -> start(100);
            connect(time_Safe_Check, &QTimer::timeout, this, &MainWindow::Check_Safe_Condition);

            // qDebug() << ui->Throttle_Slider->value() << ui->Load_Button << ui->Load_Level;
        }
    }
}

/**
 * @brief MainWindow::Check_Safe_Condition: Kiểm tra xem có đưa các giá trị điều khiển về giá trị an toàn thì mới cho phép điều khiển mô hình
 */
void MainWindow::Check_Safe_Condition()
{
    //Kiểm tra các tính năng điều khiển đã vê trạng thái an toàn chưa
    if(ui -> Throttle_Slider -> value() == (int)(DataFrame -> ThrottleLowProtectValue * 4095 / 3) &&
       ui -> Load_Button -> checkState() == 0 &&
       ui -> Load_Level -> value() == 1)
    {
        //Label Safe Condition hiển thị trạng thái an toàn
        SafeCondition = SAFE;
        ui -> SafeCondition_Text -> setText("Safe");

        //Update icon cho condition label
        img.load(":/new/icon/safe_green.png");
        pixmap = QPixmap::fromImage(img).scaled(30, 30);
        ui -> SafeCondition_Label -> setPixmap(pixmap);
        // ui -> SafeCondition_Text -> setStyleSheet("background-color: rgb(85, 255, 0);");

        //Xóa Timer kiểm tra độ an toàn sau khi kiểm tra xong
        time_Safe_Check->stop();
        delete time_Safe_Check;

        //Lấy giá trị điện áp bảo vệ cao/thấp của tay ga
        isReadSetupFromButton = false; // Đặt trạng thái cho lệnh tự động
        Read_Setup();
    }

}


/**
 * @brief MainWindow::Send_Alive: Hàm gửi tín hiệu duy trì kết nối UI với MCU
 */
void MainWindow::Send_Alive()
{
    //Gửi 1 khung duy trì kết nối
    if (serialPort->isOpen() && ConnectState == CONNECTED)
    {
        QByteArray Maintain = DataFrame -> Maintain_Connect();
        serialPort->write(Maintain);
    }
}


/**
 * @brief MainWindow::Check_Alive: Hàm kiểm tra tín hiệu duy trì kết nối UI với MCU
 */
void MainWindow::Check_Alive()
{
    //Biến đếm thời gian bị lỗi serial port
    static unsigned char DeathCount = 0;
    //Biến tạm
    static unsigned char TempCount = 0;

    //Kiểm tra tín hiệu kết nối giữa UI và STM32
    if (serialPort->isOpen() && ConnectState == CONNECTED && SafeCondition == SAFE)
    {
        //Nếu có lỗi kết nối sẽ có biến lỗi serial port đếm sau mỗi 200ms, sau 10s sẽ báo lỗi
        if(DataFrame -> AliveCount != TempCount)
        {
            //Cập nhật biến tạm
            TempCount = DataFrame -> AliveCount;
            DeathCount = 0;
        }
        else
        {
            DeathCount++;
        }
    }
    else    // Khi user chủ động ngắt kết nối thì biến đếm DeathCount tự reset về 0, khi kết nối lại thì DeathCount sẽ đếm lại từ đầu
    {
        DeathCount = 0;
    }

    //Sau 5s sẽ ngắt kết nối và báo lỗi
    if(DeathCount == 20)
    {
        // Sau khi kết thúc testing (hoặc gián đoạn đột ngột) thì lưu dữ liệu lại
        qDebug() << "value inTestingStarted in error state" << isTestingStarted;
        if (isTestingStarted)
        {
            data_storing_file.close();
            plot_data_graph_file.remove();
            data_storing_file.copy("PLOT_DATA_GRAPH.txt");
            isTestingStarted = false;
        }

        DeathCount = 0;
        ConnectState = DISCONNECTED;
        SafeCondition = UNSAFE;

        serialPort->close();
        QMessageBox::information(this, "ERROR", "Loss connection with UI!");
        ui -> Connect_Status_Text ->setText("Disconnected!");
        ui -> SafeCondition_Text -> setText("Unsafe!");

        //Update icon cho condition label
        img.load(":/new/icon/unsafe_red.png");
        pixmap = QPixmap::fromImage(img).scaled(30, 30);
        ui -> SafeCondition_Label -> setPixmap(pixmap);
        // ui -> SafeCondition_Text -> setStyleSheet("background-color: rgb(255, 0, 0);");

        //Update icon cho connection label
        img.load(":/new/icon/disconnect.png");
        pixmap = QPixmap::fromImage(img).scaled(30, 30);
        ui -> Connection_Label -> setPixmap(pixmap);
        // ui -> Connect_Status_Text -> setStyleSheet("background-color: rgb(255, 0, 0);");
    }
}


//////////////////////////////////////////////////////Các hàm của tab điều khiển mô hình//////////////////////////////////////////////////////////////////////

/**
 * @brief MainWindow::on_Throttle_Slider_valueChanged: Hàm tín hiệu tay ga
 * @param value
 */
void MainWindow::on_Throttle_Slider_valueChanged(int value)
{
    if(ConnectState == CONNECTED && SafeCondition == SAFE)
    {
        //Quy đổi từ giá trị điện áp -> Analog -> %
        int TextValue = DataFrame -> map(value, DataFrame -> ThrottleLowProtectValue * 4095 / 3, DataFrame -> ThrottleHighProtectValue * 4095 / 3, 0, 100);
        ui -> textEdit -> setText(QString::number(TextValue) + " %");

        // Log lên User History
        Debug_User_History("SLIDE THROTTLE - " + QString::number(TextValue) + " %");

        //Gửi 1 khung giá trị tay ga
        QByteArray Throttle = DataFrame -> Set_Throttle(value);
        serialPort->write(Throttle);
    }
}


/**
 * @brief MainWindow::on_Load_Button_clicked: Bật / tắt tải
 */
void MainWindow::on_Load_Button_clicked()
{
    //Gửi giá trị mức tải
    if(ConnectState == CONNECTED && SafeCondition == SAFE)
    {
        // Log lên User History
        Debug_User_History("LOAD BUTTON CLICKED - LOAD LEVEL: " + QString::number(ui->Load_Level->value()));

        //Gửi 1 khung giá trị tải
        QByteArray Load = DataFrame -> Set_Load((uint8_t)ui -> Load_Button -> isChecked(), (uint8_t)ui -> Load_Level->value());
        serialPort->write(Load);
    }
}


/**
 * @brief MainWindow::on_Load_Level_valueChanged: Chọn mức tải
 * @param arg1
 */
void MainWindow::on_Load_Level_valueChanged()
{
    on_Load_Button_clicked();
}


//////////////////////////////////////////////////////Các hàm read/write của tab "Setup"//////////////////////////////////////////////////////////////////////
/**
 * @brief MainWindow::on_Write_Setup_Button_clicked: Hàm ghi các giá trị Setup xuống STM32
 */
void MainWindow::on_Write_Setup_Button_clicked()
{
    if(ConnectState == CONNECTED && SafeCondition == SAFE &&
       ui -> Throttle_Slider -> value() == (int)(DataFrame -> ThrottleLowProtectValue * 4095 / 3) &&
       ui -> Load_Button -> checkState() == 0 &&
       ui -> Load_Level -> value() == 1&&
       DataFrame -> RPMValue < 1)
    {
        // Log to user history
        Debug_User_History("WRITE SET UP BUTTON CLICKED");

        //Gửi 1 khung giá trị (Sensor parameters & Throttle voltage setting)
        QByteArray WriteSetupValue = DataFrame -> Send_Setup_Value( (uint16_t) ui -> Speed_Disc_Value -> value(),
                                                                    (uint32_t)(ui -> Current_Sensitivity_Value -> value()*1000),
                                                                    (uint32_t)(ui -> Torque_Sensitivity_Value -> value()*1000),

                                                                    (uint32_t)(ui -> Throttle_Low_Protect_Value -> value()*1000),
                                                                    (uint32_t)(ui -> Throttle_High_Protect_Value -> value()*1000));
        serialPort->write(WriteSetupValue);

        //Khởi tạo timer loading setup write
        time_Setup_Write = new QTimer(this);
        time_Setup_Write -> start(200);

        //Signal & Slot thay đổi loading setup
        connect(time_Setup_Write, &QTimer::timeout, this, &MainWindow::Loading_Setup_Write);
    }
}


/**
 * @brief MainWindow::Loading_Setup_Write: Hàm điều chỉnh thanh loading khi write setp xuống STM32
 */
void MainWindow::Loading_Setup_Write()
{
    static uint8_t progressbar_value = 0;
    static uint8_t temptime = 0;

    //Sau khi write setup thành công
    if(DataFrame -> SetupWriteSuccess == TRUE)
    {
        ui -> progressBar -> setValue(100);
        ui -> Setup_Written_Status_Label -> setText("Setup value written sucessfully!");
        progressbar_value = 0;
        temptime += 1;

        //Set lại giá trị cho slider sau khi write setup thành công
        DataFrame -> ThrottleHighProtectValue = ui -> Throttle_High_Protect_Value -> value();
        DataFrame -> ThrottleLowProtectValue = ui -> Throttle_Low_Protect_Value -> value();
        ui -> Throttle_Slider -> setMaximum((int)(DataFrame -> ThrottleHighProtectValue * 4095 / 3));
        ui -> Throttle_Slider -> setMinimum((int)(DataFrame -> ThrottleLowProtectValue * 4095 / 3));
        ui->Throttle_Slider->setValue((int)(DataFrame -> ThrottleLowProtectValue * 4095 / 3));

        //Set lại giá trị trên text edit của throttle
        int ThrottleValueAfterWriteSetup = DataFrame -> map(ui -> Throttle_Slider -> value(), DataFrame -> ThrottleLowProtectValue * 4095 / 3, DataFrame -> ThrottleHighProtectValue * 4095 / 3, 0, 100);
        ui -> textEdit -> setText(QString::number(ThrottleValueAfterWriteSetup) + " %");
    }
    else
    {
        //Widget cộng dồn lên từ từ
        ui -> progressBar -> setValue(progressbar_value + 10);
        ui -> Setup_Written_Status_Label -> setText("Setup value are written...");
    }

    //After write setup successfully 4 seconds
    if(temptime >= 4)
    {
        temptime = 0;
        DataFrame -> SetupWriteSuccess = FALSE;
        ui -> progressBar -> setValue(0);
        ui -> Setup_Written_Status_Label -> setText("");
        time_Setup_Write -> stop();
        delete time_Setup_Write;
    }
}


/**
 * @brief MainWindow::on_Read_Setup_Button_clicked: Hàm đọc các giá trị Setup từ STM32
 */
void MainWindow::on_Read_Setup_Button_clicked()
{
    // Log to user history
    Debug_User_History("READ SET UP BUTTON CLICKED");

    isReadSetupFromButton = true; // Đặt trạng thái cho lệnh từ nút
    Read_Setup();
}


/**
 * @brief MainWindow::on_Read_Default_Setup_Button_clicked: Hàm đọc các giá trị Setup default cho STM32
 */
void MainWindow::on_Read_Default_Setup_Button_clicked()
{
    if(ConnectState == CONNECTED && SafeCondition == SAFE)
    {
        // Log to user history
        Debug_User_History("READ DEFAULT SET UP BUTTON CLICKED");

        //Sensor parameters setting
        ui -> Speed_Disc_Value -> setValue(45);
        ui -> Current_Sensitivity_Value -> setValue(0.25);
        ui -> Torque_Sensitivity_Value -> setValue(2.34);

        //Throttle voltage setting
        ui -> Throttle_Low_Protect_Value  -> setValue(0.3);
        ui -> Throttle_High_Protect_Value -> setValue(4.85);
    }
}


/**
 * @brief MainWindow::Update_Setup: Slot đọc các giá trị Setup từ STM32
 */
void MainWindow::Update_Setup()
{

    if(!isReadSetupFromButton)
    {
        DataFrame -> DiscValue = DataFrame -> DiscValue_UI;
        DataFrame -> CurSenValue = DataFrame -> CurSenValue_UI;
        DataFrame -> TorqueSenValue = DataFrame -> TorqueSenValue_UI;
        DataFrame -> ThrottleLowProtectValue = DataFrame -> ThrottleLowProtectValue_UI;
        DataFrame -> ThrottleHighProtectValue = DataFrame -> ThrottleHighProtectValue_UI;

        ui -> Throttle_Slider -> setMaximum((int)(DataFrame -> ThrottleHighProtectValue * 4095 / 3));
        ui -> Throttle_Slider -> setMinimum((int)(DataFrame -> ThrottleLowProtectValue * 4095 / 3));
        ui->Throttle_Slider->setValue((int)(DataFrame -> ThrottleLowProtectValue * 4095 / 3));
    }
    else
    {
        //Sensor parameters setting
        ui -> Speed_Disc_Value -> setValue(DataFrame -> DiscValue_UI);
        ui -> Current_Sensitivity_Value -> setValue(DataFrame -> CurSenValue_UI);
        ui -> Torque_Sensitivity_Value -> setValue(DataFrame -> TorqueSenValue_UI);

        //Throttle voltage setting
        ui -> Throttle_Low_Protect_Value  -> setValue(DataFrame -> ThrottleLowProtectValue_UI);
        ui -> Throttle_High_Protect_Value -> setValue(DataFrame -> ThrottleHighProtectValue_UI);
    }

}


//////////////////////////////////////////////////////Các hàm vẽ đồ thị của tab "Data Analysis"//////////////////////////////////////////////////////////////////

/**
 * @brief MainWindow::Send_Realtime_Data_Request: Hàm tín hiệu yêu cầu real-time data (timer)
 */
void MainWindow::Send_Realtime_Data_Request()
{

    // //Gửi yêu cầu dữ liệu real-time
    if(/*ui -> Realtime_Button -> isChecked() && */ConnectState == CONNECTED && SafeCondition == SAFE)
    {
        //Gửi 1 khung yêu cầu realtime data
        QByteArray Realtime =  DataFrame -> Get_Realtime_Data();
        serialPort->write(Realtime);
    }

}


/**
 * @brief MainWindow::Read_Realtime_Data: Slot đọc dữ liệu real-time
 */
void MainWindow::Read_Realtime_Data()
{
    // if(ui -> Realtime_Button -> isChecked())
    // {
    //     ui -> RPM_Value -> setText(QString::number(DataFrame -> RPMValue, 'f', 2));
    //     ui -> Torque_Value -> setText(QString::number(DataFrame -> TorqueValue, 'f', 2));
    //     ui -> Motor_Volt_Value -> setText(QString::number(DataFrame -> BatVolt, 'f', 2));
    //     ui -> Gen_Volt_Value -> setText(QString::number(DataFrame -> GenVolt, 'f', 2));
    //     ui -> Motor_Cur_Value -> setText(QString::number(DataFrame -> BatCur, 'f', 2));
    //     ui -> Gen_Cur_Value -> setText(QString::number(DataFrame -> GenCur, 'f', 2));
    // }

    // Đưa dữ liệu lên tab Display
    ui->speed_text->setText(QString::number(DataFrame->RPMValue, 'f', 0));
    ui->torque_text->setText(QString::number(DataFrame->TorqueValue, 'f', 0));
    ui->motor_voltage_text->setText(QString::number(DataFrame->BatVolt, 'f', 2));
    ui->generator_voltage_text->setText(QString::number(DataFrame->GenVolt, 'f', 2));
    ui->motor_current_text->setText(QString::number(DataFrame->BatCur, 'f', 2));
    ui->generator_current_text->setText(QString::number(DataFrame->GenCur, 'f', 2));

    // Đưa dữ liệu lên Gauge
    needle_speed->setCurrentValue(DataFrame->RPMValue);
    needle_torque->setCurrentValue(DataFrame->TorqueValue);
}


/**
 * @brief MainWindow::on_Zoom_Drag_Button_clicked: Bật/tắt chế độ zoom/Drag trên đồ thị
 */
void MainWindow::on_Zoom_Drag_Button_clicked()
{
    //Set tương tác với đồ thị
    if(ui -> Zoom_Drag_Button -> isChecked())
    {
        // ui->Voltage_Plot->setInteractions(QCP::iRangeDrag | QCP::iRangeZoom);
        // ui->Current_Plot->setInteractions(QCP::iRangeDrag | QCP::iRangeZoom);
        // ui->Torque_Plot->setInteractions(QCP::iRangeDrag | QCP::iRangeZoom);
        // ui->RPM_Plot->setInteractions(QCP::iRangeDrag | QCP::iRangeZoom);

        // Log to user history
        Debug_User_History("ZOOM/DRAG BUTTON CLICKED");

        ui->graph_screen->setInteractions(QCP::iRangeDrag | QCP::iRangeZoom);
        // Cuộn trục Y phải
        // connect(ui->graph_screen->yAxis, SIGNAL(rangeChanged(QCPRange)), ui->graph_screen->yAxis2, SLOT(setRange(QCPRange)));
    }
    else
    {
        // ui->Voltage_Plot->setInteractions(QCP::iNone);
        // ui->Current_Plot->setInteractions(QCP::iNone);
        // ui->Torque_Plot->setInteractions(QCP::iNone);
        // ui->RPM_Plot->setInteractions(QCP::iNone);

        ui->graph_screen->setInteractions(QCP::iNone);
        // disconnect(ui->graph_screen->yAxis, SIGNAL(rangeChanged(QCPRange)), ui->graph_screen->yAxis2, SLOT(setRange(QCPRange)));
    }
}


/**
 * @brief MainWindow::Plot_Realtime_Data: Slot vẽ đồ thị realtime data
 */
void MainWindow::Plot_Realtime_Data()
{
    static double key = 0.0;

    if(ConnectState == CONNECTED && SafeCondition == SAFE)
    {
        static QElapsedTimer time;

        if (!time.isValid())
        {
            time.start();
        }

        // calculate two new data points:
        key = time.elapsed() / 1000.0; // time elapsed since start of demo, in seconds

        static double lastPointKey = 0;

        if (key - lastPointKey > 0.002) // at most add point every 2 ms
        {
            //Thêm dữ liệu vào đồ thị
            // ui->Voltage_Plot->graph(0)->addData(key, DataFrame -> BatVolt);
            // ui->Voltage_Plot->graph(1)->addData(key, DataFrame -> GenVolt);
            // ui->Current_Plot->graph(0)->addData(key, DataFrame -> BatCur);
            // ui->Current_Plot->graph(1)->addData(key, DataFrame -> GenCur);
            // ui->Torque_Plot->graph(0)->addData(key, DataFrame -> TorqueValue);
            // ui->RPM_Plot->graph(0)->addData(key, DataFrame -> RPMValue);

            // Thêm Dữ Liệu Vào đồ thị
            if (ui -> Realtime_Button -> isChecked())
            {
                if (ui->speed_checked->isChecked())
                    ui->graph_screen->graph(0)->addData(key, DataFrame->RPMValue);

                if (ui->torque_checked->isChecked())
                    ui->graph_screen->graph(1)->addData(key, DataFrame->TorqueValue);

                if (ui->voltage_checked->isChecked())
                {
                    ui->graph_screen->graph(2)->addData(key, DataFrame->BatVolt);
                    ui->graph_screen->graph(3)->addData(key, DataFrame->GenVolt);
                }

                if (ui->current_checked->isChecked())
                {
                    ui->graph_screen->graph(4)->addData(key, DataFrame->BatCur);
                    ui->graph_screen->graph(5)->addData(key, DataFrame->GenCur);
                }
            }

            //Chỉ cập nhật phạm vi trục nếu không ở chế độ zoom
            if (!ui->Zoom_Drag_Button->isChecked())
            {
                // /**
                //  * Xử lý trục Y cho đồ thị Voltage
                //  */
                // double minVolt = std::min(
                //     ui->Voltage_Plot->graph(0)->dataMainValue(ui->Voltage_Plot->graph(0)->dataCount() - 1),
                //     ui->Voltage_Plot->graph(1)->dataMainValue(ui->Voltage_Plot->graph(1)->dataCount() - 1)
                //     );
                // double maxVolt = std::max(
                //     ui->Voltage_Plot->graph(0)->dataMainValue(ui->Voltage_Plot->graph(0)->dataCount() - 1),
                //     ui->Voltage_Plot->graph(1)->dataMainValue(ui->Voltage_Plot->graph(1)->dataCount() - 1)
                //     );

                // // Tính toán toàn bộ phạm vi dữ liệu trong khoảng thời gian hiển thị
                // for (int i = 0; i < ui->Voltage_Plot->graph(0)->dataCount(); ++i)
                // {
                //     double xVal = ui->Voltage_Plot->graph(0)->dataMainKey(i);

                //     if (xVal >= key - 8) // Chỉ xét dữ liệu trong 8 giây gần nhất (theo trục X)
                //     {
                //         minVolt = std::min(minVolt, ui->Voltage_Plot->graph(0)->dataMainValue(i));
                //         minVolt = std::min(minVolt, ui->Voltage_Plot->graph(1)->dataMainValue(i));
                //         maxVolt = std::max(maxVolt, ui->Voltage_Plot->graph(0)->dataMainValue(i));
                //         maxVolt = std::max(maxVolt, ui->Voltage_Plot->graph(1)->dataMainValue(i));
                //     }
                // }

                // // Thêm padding (khoảng hở) trên và dưới (ví dụ 10% của phạm vi dữ liệu)
                // double padding = (maxVolt - minVolt) * 0.1; // Padding 10%

                // if (padding < 1.0)
                // {
                //     padding = 1.0; // Đảm bảo padding tối thiểu là 1
                // }

                // ui->Voltage_Plot->yAxis->setRange(minVolt - padding, maxVolt + padding);

                // /**
                //  * Xử lý trục Y cho đồ thị Current
                //  */
                // double minCur = std::min(
                //     ui->Current_Plot->graph(0)->dataMainValue(ui->Current_Plot->graph(0)->dataCount() - 1),
                //     ui->Current_Plot->graph(1)->dataMainValue(ui->Current_Plot->graph(1)->dataCount() - 1)
                //     );
                // double maxCur = std::max(
                //     ui->Current_Plot->graph(0)->dataMainValue(ui->Current_Plot->graph(0)->dataCount() - 1),
                //     ui->Current_Plot->graph(1)->dataMainValue(ui->Current_Plot->graph(1)->dataCount() - 1)
                //     );

                // for (int i = 0; i < ui->Current_Plot->graph(0)->dataCount(); ++i)
                // {
                //     double xVal = ui->Current_Plot->graph(0)->dataMainKey(i);
                //     if (xVal >= key - 8)
                //     {
                //         minCur = std::min(minCur, ui->Current_Plot->graph(0)->dataMainValue(i));
                //         minCur = std::min(minCur, ui->Current_Plot->graph(1)->dataMainValue(i));
                //         maxCur = std::max(maxCur, ui->Current_Plot->graph(0)->dataMainValue(i));
                //         maxCur = std::max(maxCur, ui->Current_Plot->graph(1)->dataMainValue(i));
                //     }
                // }

                // // Thêm padding (khoảng hở) trên và dưới (ví dụ 10% của phạm vi dữ liệu)
                // padding = (maxCur - minCur) * 0.1; // Padding 10%

                // if (padding < 1.0)
                // {
                //     padding = 1.0;  // Đảm bảo padding tối thiểu là 1
                // }

                // ui->Current_Plot->yAxis->setRange(minCur - padding, maxCur + padding);

                // /**
                //  * Xử lý trục Y cho đồ thị Torque
                //  */
                // double minTorque = ui->Torque_Plot->graph(0)->dataMainValue(ui->Torque_Plot->graph(0)->dataCount() - 1);
                // double maxTorque = ui->Torque_Plot->graph(0)->dataMainValue(ui->Torque_Plot->graph(0)->dataCount() - 1);

                // for (int i = 0; i < ui->Torque_Plot->graph(0)->dataCount(); ++i)
                // {
                //     double xVal = ui->Torque_Plot->graph(0)->dataMainKey(i);
                //     if (xVal >= key - 8)
                //     {
                //         minTorque = std::min(minTorque, ui->Torque_Plot->graph(0)->dataMainValue(i));
                //         maxTorque = std::max(maxTorque, ui->Torque_Plot->graph(0)->dataMainValue(i));
                //     }
                // }

                // // Thêm padding (khoảng hở) trên và dưới (ví dụ 10% của phạm vi dữ liệu)
                // padding = (maxTorque - minTorque) * 0.1;     // Padding 10%


                // if(padding < 1.0)
                // {
                //     padding = 1.0; // Đảm bảo padding tối thiểu là 1
                // }

                // ui->Torque_Plot->yAxis->setRange(minTorque - padding, maxTorque + padding);

                // /**
                //  * Xử lý trục Y cho đồ thị RPM
                //  */
                // double minRPM = ui->RPM_Plot->graph(0)->dataMainValue(ui->RPM_Plot->graph(0)->dataCount() - 1);
                // double maxRPM = ui->RPM_Plot->graph(0)->dataMainValue(ui->RPM_Plot->graph(0)->dataCount() - 1);

                // for (int i = 0; i < ui->RPM_Plot->graph(0)->dataCount(); ++i)
                // {
                //     double xVal = ui->RPM_Plot->graph(0)->dataMainKey(i);
                //     if (xVal >= key - 8)
                //     {
                //         minRPM = std::min(minRPM, ui->RPM_Plot->graph(0)->dataMainValue(i));
                //         maxRPM = std::max(maxRPM, ui->RPM_Plot->graph(0)->dataMainValue(i));
                //     }
                // }

                // // Thêm padding (khoảng hở) trên và dưới (ví dụ 10% của phạm vi dữ liệu)
                // padding = (maxRPM - minRPM) * 0.1;  // Padding 10%

                // if (padding < 1.0)
                // {
                //     padding = 1.0;
                // }

                // ui->RPM_Plot->yAxis->setRange(minRPM - padding, maxRPM + padding);

                /**
                 * Xử lý trục Y
                 */
                // ui->graph_screen->graph(0)->rescaleValueAxis();
                // ui->graph_screen->graph(1)->rescaleValueAxis();

                double min_value_y_asix_left = std::numeric_limits<double>::infinity();
                double max_value_y_asix_left = -std::numeric_limits<double>::infinity();

                // Tính toán giá trị min - max trong 8 giây gần nhất

                // Đoạn này bug out of bound
                // for (int index = 0; index < ui->graph_screen->graph(0)->dataCount(); index++)
                // {
                //     double x_value = ui->graph_screen->graph(0)->dataMainKey(index);
                //     if (x_value >= key - 8)
                //     {
                //         min_value_y_asix_left = std::min(min_value_y_asix_left, ui->graph_screen->graph(0)->dataMainValue(index));
                //         min_value_y_asix_left = std::min(min_value_y_asix_left, ui->graph_screen->graph(1)->dataMainValue(index));
                //         min_value_y_asix_left = std::min(min_value_y_asix_left, ui->graph_screen->graph(2)->dataMainValue(index));
                //         min_value_y_asix_left = std::min(min_value_y_asix_left, ui->graph_screen->graph(3)->dataMainValue(index));
                //         min_value_y_asix_left = std::min(min_value_y_asix_left, ui->graph_screen->graph(4)->dataMainValue(index));
                //         min_value_y_asix_left = std::min(min_value_y_asix_left, ui->graph_screen->graph(5)->dataMainValue(index));

                //         max_value_y_asix_left = std::max(max_value_y_asix_left, ui->graph_screen->graph(0)->dataMainValue(index));
                //         max_value_y_asix_left = std::max(max_value_y_asix_left, ui->graph_screen->graph(1)->dataMainValue(index));
                //         max_value_y_asix_left = std::max(max_value_y_asix_left, ui->graph_screen->graph(2)->dataMainValue(index));
                //         max_value_y_asix_left = std::max(max_value_y_asix_left, ui->graph_screen->graph(3)->dataMainValue(index));
                //         max_value_y_asix_left = std::max(max_value_y_asix_left, ui->graph_screen->graph(4)->dataMainValue(index));
                //         max_value_y_asix_left = std::max(max_value_y_asix_left, ui->graph_screen->graph(5)->dataMainValue(index));
                //     }
                // }

                for (int index = 0; index < 6; index++)
                {
                    QCPGraph *current_graph = ui->graph_screen->graph(index);

                    if (!current_graph || current_graph->dataCount() == 0)      // Nếu graph trống hoặc graph ko có dữ liệu
                        continue;

                    for (int current = 0; current < current_graph->dataCount(); current++)
                    {
                        double x_val = current_graph->dataMainKey(current);
                        if (x_val >= key - 8)
                        {
                            min_value_y_asix_left = std::min(min_value_y_asix_left, current_graph->dataMainValue(current));
                            max_value_y_asix_left = std::max(max_value_y_asix_left, current_graph->dataMainValue(current));
                        }
                    }
                }

                // Thêm khoảng hở (padding) trên và dưới (10% phạm vi dữ liệu)
                double padding = (max_value_y_asix_left - min_value_y_asix_left) * 0.1;
                if (padding < 1.00)
                    padding = 1.00;

                ui->graph_screen->yAxis->setRange(min_value_y_asix_left - padding, max_value_y_asix_left + padding);

                /**
                 * Xử lý trục Y phải
                 */
                // ui->graph_screen->graph(2)->rescaleValueAxis();
                // ui->graph_screen->graph(3)->rescaleValueAxis();
                // ui->graph_screen->graph(4)->rescaleValueAxis();
                // ui->graph_screen->graph(5)->rescaleValueAxis();

                // double min_value_y_asix_right = std::numeric_limits<double>::infinity();
                // double max_value_y_asix_right = -std::numeric_limits<double>::infinity();

                // for (int index = 0; index < ui->graph_screen->graph(0)->dataCount(); index++)
                // {
                //     double x_value = ui->graph_screen->graph(0)->dataMainKey(index);
                //     if (x_value >= key - 8)
                //     {
                //         // min_value_y_asix_right = std::min(min_value_y_asix_right, ui->graph_screen->graph(2)->dataMainValue(index));
                //         // min_value_y_asix_right = std::min(min_value_y_asix_right, ui->graph_screen->graph(3)->dataMainValue(index));
                //         // min_value_y_asix_right = std::min(min_value_y_asix_right, ui->graph_screen->graph(4)->dataMainValue(index));
                //         // min_value_y_asix_right = std::min(min_value_y_asix_right, ui->graph_screen->graph(5)->dataMainValue(index));

                //         // max_value_y_asix_right = std::max(max_value_y_asix_right, ui->graph_screen->graph(2)->dataMainValue(index));
                //         // max_value_y_asix_right = std::max(max_value_y_asix_right, ui->graph_screen->graph(3)->dataMainValue(index));
                //         // max_value_y_asix_right = std::max(max_value_y_asix_right, ui->graph_screen->graph(4)->dataMainValue(index));
                //         // max_value_y_asix_right = std::max(max_value_y_asix_right, ui->graph_screen->graph(5)->dataMainValue(index));

                //         for (int index_graph = 2; index_graph < 6; index_graph++)
                //         {
                //             min_value_y_asix_right = std::min(min_value_y_asix_right, ui->graph_screen->graph(index_graph)->dataMainValue(index));
                //             max_value_y_asix_right = std::max(max_value_y_asix_right, ui->graph_screen->graph(index_graph)->dataMainValue(index));
                //         }
                //     }
                // }

                // padding = (max_value_y_asix_right - min_value_y_asix_right) * 0.1;
                // if (padding < 1.0)
                //     padding = 1.00;

                // ui->graph_screen->yAxis2->setRange(min_value_y_asix_right - padding, max_value_y_asix_right + padding);

                lastPointKey = key;
            }
        }

        take_data_timer = key;

        //Làm cho trục X cuộn theo data (range size cố định là 8)
        // ui->Voltage_Plot->xAxis->setRange(key, 8, Qt::AlignRight);
        // ui->Voltage_Plot->replot();
        // ui->Current_Plot->xAxis->setRange(key, 8, Qt::AlignRight);
        // ui->Current_Plot->replot();
        // ui->Torque_Plot->xAxis->setRange(key, 8, Qt::AlignRight);
        // ui->Torque_Plot->replot();
        // ui->RPM_Plot->xAxis->setRange(key, 8, Qt::AlignRight);
        // ui->RPM_Plot->replot();

        // Làm trục X cuộn theo data (range size cố định là 8)
        ui->graph_screen->xAxis->setRange(key, 8, Qt::AlignRight);
        // Cập nhật đồ thị
        ui->graph_screen->replot();
    }
}

//////////////////////////////////////////////////////Hàm xử lý dữ liệu nhận về qua serial port////////////////////////////////////////////////////////////////

/**
 * @brief MainWindow::Read_Receive_Data: Slot đọc dữ liệu nhận về từ STM32 thông qua serialport
 */
void MainWindow:: Read_Receive_Data()
{
    // qDebug() << "Jump to read receive data";
    //Buffer cho data nhận về qua serial port
    static QByteArray buffer;
    int datalength = 0;

    while(serialPort -> bytesAvailable() > 0)
    {
        //Lưu dữ liệu nhận từ serialport vào buffer
        QByteArray data = serialPort -> read(1);
        // qDebug() << data;
        buffer.append(data);
        data.clear();

        //Kiểm tra độ dài data
        if (buffer.size() > 2)
        {

            switch (buffer[0])  //Start byte
            {
                case 2:     //1 start byte, 1 length byte
                    datalength = buffer[1];

                    //Data length sai thì xóa buffer, out
                    if (datalength <= 0)
                    {
                        buffer.clear();
                        break;
                    }
                    break;

                default:
                    buffer.clear();
                    break;
            }

        }

        //Kiểm tra nếu size của buffer không bằng data length thì sẽ không xử lý data
        if(buffer.size() >= (datalength + 5))
        {
            emit Debug_Receive_Data(buffer);

            //Giải mã dữ liệu
            // qDebug() << "Jump to process data";
            DataFrame -> Process_Data(buffer);      //Xử lý data nhận về
            buffer.clear();                         //Xóa dữ liệu trong buffer
        }

    }

}


//////////////////////////////////////////////////////Các hàm utility//////////////////////////////////////////////////////////////////////

/**
 * @brief MainWindow::Byte_Array_To_Hex: Hàm biến giá trị trong array thành kí tự "Số HEX" để hiển thị
 * @param data
 * @return
 */
QString MainWindow::Byte_Array_To_Hex(const QByteArray &data) {
    QString hexString;

    for (const auto &byte : data)
    {
        hexString.append(QString::number(static_cast<unsigned char>(byte), 16).rightJustified(2, '0'));
        hexString.append(' '); // Thêm khoảng trắng giữa các byte
    }

    return hexString.trimmed(); // Xóa khoảng trắng thừa ở cuối
}


/**
 * @brief MainWindow::Debug_Transmit_Data: Hàm dùng để debug data gửi đi
 * @param to_send
 */
void MainWindow::Debug_Transmit_Data(QByteArray to_send)
{
    //Cập nhật dữ liệu nhận về vào Data Debug
    if(ui -> Stream_Data_Button -> isChecked())
    {
        // Lấy thời gian hiện tại
        QTime currentTime = QTime::currentTime();

        // Định dạng thời gian thành "HH:mm:ss"
        QString timeText = currentTime.toString("HH:mm:ss");

        // Cập nhật lên QTextEdit trong Data Debug
        ui -> TransmitData -> append(timeText + ":    " + Byte_Array_To_Hex(to_send) + "  -  (ID Data: " + QString::number(to_send[2]) + ")");
    }
}


/**
 * @brief MainWindow::Debug_Receive_Data: Hàm dùng để debug data nhận về
 * @param buffer
 */
void MainWindow::Debug_Receive_Data(QByteArray buffer)
{
    //Cập nhật dữ liệu nhận về vào Data Debug
    if(ui -> Stream_Data_Button -> isChecked())
    {
        // Lấy thời gian hiện tại
        QTime currentTime = QTime::currentTime();

        // Định dạng thời gian thành "HH:mm:ss"
        QString timeText = currentTime.toString("HH:mm:ss");

        // Cập nhật lên QTextEdit trong Data Debug
        ui -> ReceiveData -> append(timeText + ":    " + Byte_Array_To_Hex(buffer) + "  -  (ID Data: " + QString::number(buffer[2]) + ")");
    }
}

/**
 * @brief MainWindow::Read_Setup: Hàm gửi lệnh yêu cầu các dữ liệu setup từ STM32
 */
void MainWindow::Read_Setup()
{
    if(ConnectState == CONNECTED && SafeCondition == SAFE)
    {
        //Gửi 1 khung giá trị tải
        QByteArray ReadSetupValue = DataFrame -> Read_Setup_Value();
        serialPort->write(ReadSetupValue);
    }
}

///////////////////////////////////////////////////// Các hàm log/lưu trữ dữ liệu ////////////////////////////////////////////////////////////

/**
 * @brief MainWindow::Debug_User_History: Hàm lưu lịch sử người dùng vào file
 */
void MainWindow::Debug_User_History(const QString& display)
{
    QTime currentTime = QTime::currentTime();
    QString time_text = currentTime.toString("HH:mm:ss");

    // Log lên User History
    ui->UserHistory->append(time_text + " - " + display + "\n");

    // Gửi xuống file lưu trữ
    QTextStream stream(&user_history_file);
    stream << time_text + " - " + display + "\n";
    stream.flush();
}

/**
 * @brief MainWindow::Log_Data: Hàm đưa dữ liệu lên bảng và lưu xuống file
 */
void MainWindow::Log_Data()
{
    if (/*ui->Realtime_Button->isChecked() && */ConnectState == CONNECTED && SafeCondition == SAFE)
    {
        // Định dạng thời gian hiển thị
        QTime currentTime = QTime::currentTime();
        QString time_text = currentTime.toString("HH:mm:ss");

        // Lưu dữ liệu xuống file để gửi lên đồ thị
        if (data_storing_file.isOpen())
        {
            // qDebug() << "DATA_STORING opens successfull";

            QTextStream stream(&data_storing_file);

            stream << DataFrame->RPMValue << "/"
                   << DataFrame->TorqueValue << "/"
                   << DataFrame->BatVolt << "/"
                   << DataFrame->GenVolt << "/"
                   << DataFrame->BatCur << "/"
                   << DataFrame->GenCur << "/"
                   << take_data_timer << "/"
                   << ui->Load_Level->value() << "/"
                   << ui->Load_Button->isChecked() << "\n";

            stream.flush();
        }

        // Test timer
        // qDebug() << take_data_timer;

        // Hiển thị dữ liệu trên bảng
        ui->Table_data->item(0, 2)->setText(QString::number(DataFrame->RPMValue, 'f', 0));
        ui->Table_data->item(0, 3)->setText(QString::number(DataFrame->TorqueValue, 'f', 0));
        ui->Table_data->item(0, 4)->setText(QString::number(DataFrame->BatVolt, 'f', 2));
        ui->Table_data->item(0, 5)->setText(QString::number(DataFrame->GenVolt, 'f', 2));
        ui->Table_data->item(0, 6)->setText(QString::number(DataFrame->BatCur, 'f', 2));
        ui->Table_data->item(0, 7)->setText(QString::number(DataFrame->GenCur, 'f', 2));
        ui->Table_data->item(0, 8)->setText(time_text);
    }
}

/**
 * @brief MainWindow::Plot_History_Data_To_Graph: Hàm đưa dữ liệu lưu trữ ngược lên đồ thị
 */
void MainWindow::Plot_History_Data_To_Graph()
{
    // 2 trường hợp (1 là file có dữ liệu, 2 là file trống dữ liệu)
    // Chỉ load dữ liệu khi click history data button
    if (ui->History_Data_Button->isChecked())
    {
        // Kiểm tra file có đang mở ko
        if (plot_data_graph_file.isOpen())
            plot_data_graph_file.close();

        // Kiểm tra xem file có dữ liệu không
        // File không có dữ liệu -> Test lần đầu
        // File có dữ liệu -> Đã Test nhiều lần

        // qDebug() << "Size plot data graph" << plot_data_graph_file.size();
        if (plot_data_graph_file.size() != 0)
        {
            // Tạo cấu trúc dữ liệu để để lưu trữ dữ liệu đọc từ file
            QVector <double> speed_values;
            QVector <double> torque_values;
            QVector <double> motor_voltage_values;
            QVector <double> gen_voltage_values;
            QVector <double> motor_current_values;
            QVector <double> gen_current_values;
            QVector <double> times;

            // Kiểm tra xem file có đang mở ở chế độ khác không
            if (plot_data_graph_file.isOpen())
                plot_data_graph_file.close();

            // Mở file ở chế độ đọc đưa dữ liệu lên đồ thị
            plot_data_graph_file.open(QIODevice::ReadOnly);
            if (plot_data_graph_file.isOpen())
            {
                // qDebug() << "PLOT_DATA_GRAPH opens successfull";

                // QTime time_0;                       // Lưu mốc thời gian đầu tiên
                // bool is_first_line = true;          // Kiểm tra có phải là dòng đầu tiên không

                // Xử lí dữ liệu đọc từ file
                while (plot_data_graph_file.atEnd() == false)
                {
                    QString line = plot_data_graph_file.readLine();       // Đọc từng dòng của file
                    line = line.trimmed();         // Bỏ \r và \n
                    line.push_back('/');           // Thêm / để đọc giá trị cuối
                    QVector <QString> data_from_file;

                    // Xử lí dữ liệu đọc từ line để lấy giá trị
                    int first = 0;
                    while (first < line.length())
                    {
                        int second = first;
                        while (line[second] != '/')
                            second++;

                        int length_data = second - first;
                        QString data = line.mid(first, length_data);
                        data_from_file.push_back(data);

                        // qDebug() << first << second << data << line.length();
                        first = second + 1;
                    }

                    // for (const QString& value : data_from_file)
                    //     qDebug() << value;

                    // Đưa dữ liệu vào các thành phần
                    speed_values.push_back(data_from_file[0].toDouble());
                    torque_values.push_back(data_from_file[1].toDouble());
                    motor_voltage_values.push_back(data_from_file[2].toDouble());
                    gen_voltage_values.push_back(data_from_file[3].toDouble());
                    motor_current_values.push_back(data_from_file[4].toDouble());
                    gen_current_values.push_back(data_from_file[5].toDouble());
                    times.push_back(data_from_file[6].toDouble());

                    // QTime time_t = QTime::fromString(data_from_file[6], "HH:mm:ss");
                    // if (is_first_line)
                    // {
                    //     time_0 = time_t;
                    //     is_first_line = false;
                    // }

                    // double seconds = time_0.secsTo(time_t);
                    // times.push_back(seconds);
                }

                // qDebug() << times.size() << speed_values.size();
                // for (const double& val : times)
                //     qDebug() << val;

                // qDebug() << speed_values.size();
                // for (const float& val : speed_values)
                //     qDebug() << val;

                // Tạo trục X (Sai do bùa chú, tính lộn)
                // QVector <double> x_asix(speed_values.size());
                // for (int index = 0; index < x_asix.size(); index++)
                //     x_asix[index] = index / 5.00;

                // Đưa dữ liệu lên đồ thị
                // ui->graph_screen->graph(6)->setData(times, speed_values);
                // ui->graph_screen->graph(7)->setData(times, torque_values);
                // ui->graph_screen->graph(8)->setData(times, motor_voltage_values);
                // ui->graph_screen->graph(9)->setData(times, gen_voltage_values);
                // ui->graph_screen->graph(10)->setData(times, motor_current_values);
                // ui->graph_screen->graph(11)->setData(times, gen_current_values);

                for (int index = 0; index < speed_values.size(); index++)
                {
                    // Đưa dữ liệu lên đồ thị
                    ui->graph_screen->graph(6)->addData(times[index], speed_values[index]);
                    ui->graph_screen->graph(7)->addData(times[index], torque_values[index]);
                    ui->graph_screen->graph(8)->addData(times[index], motor_voltage_values[index]);
                    ui->graph_screen->graph(9)->addData(times[index], gen_voltage_values[index]);
                    ui->graph_screen->graph(10)->addData(times[index], motor_current_values[index]);
                    ui->graph_screen->graph(11)->addData(times[index], gen_current_values[index]);

                    // Cập nhật thanh loading
                    ui->History_Data_Loading->setValue(index);
                }

                // Scale trục Y
                if (!ui->Zoom_Drag_Button->isChecked())
                {
                    // Xử lí trục Y cho đồ thị
                    double min_value_y_asix_left = std::numeric_limits<double>::infinity();
                    double max_value_y_asix_left = -std::numeric_limits<double>::infinity();

                    for (int index = 6; index < ui->graph_screen->graphCount(); index++)
                    {
                        QCPGraph *current_graph = ui->graph_screen->graph(index);

                        if (!current_graph || current_graph->dataCount() == 0)      // Nếu graph trống hoặc graph ko có dữ liệu
                            continue;

                        for (int current = 0; current < current_graph->dataCount(); current++)
                        {
                            min_value_y_asix_left = std::min(min_value_y_asix_left, current_graph->dataMainValue(current));
                            max_value_y_asix_left = std::max(max_value_y_asix_left, current_graph->dataMainValue(current));
                        }
                    }

                    // Thêm khoảng hở (padding) trên và dưới (10% phạm vi dữ liệu)
                    double padding = (max_value_y_asix_left - min_value_y_asix_left) * 0.1;
                    if (padding < 1.00)
                        padding = 1.00;

                    ui->graph_screen->yAxis->setRange(min_value_y_asix_left - padding, max_value_y_asix_left + padding);
                }

                ui->graph_screen->replot();
            }
        }
    }
}

/**
 * @brief MainWindow::Init_Gauge: Khởi tạo các đồng hồ hiển thị
 */
void MainWindow::Init_Gauge()
{
    // SPEED GAUGE
    ui->Speed_Gauge->addBackground(99);
    QcBackgroundItem *bkg1 = ui->Speed_Gauge->addBackground(98);
    bkg1->clearrColors();
    bkg1->addColor(0.1,QColor(37, 37, 37));
    bkg1->addColor(1.0,QColor(37, 37, 37));

    QcBackgroundItem *bkg2 = ui->Speed_Gauge->addBackground(88);
    bkg2->clearrColors();
    bkg2->addColor(0.1,QColor(0, 127, 204));
    bkg2->addColor(1.0,QColor(0, 127, 204));

    ui->Speed_Gauge->addArc(60);

    QcDegreesItem* degree_speed = ui->Speed_Gauge->addDegrees(98);
    degree_speed->setValueRange(0, 500);
    degree_speed->setStep(50);

    ui->Speed_Gauge->addColorBand(55);

    QcValuesItem* value_speed = ui->Speed_Gauge->addValues(75);
    value_speed->setValueRange(0, 500);
    value_speed->setStep(50);

    ui->Speed_Gauge->addLabel(70)->setText("RPM");
    QcLabelItem *lab = ui->Speed_Gauge->addLabel(40);
    lab->setText("0");
    needle_speed = ui->Speed_Gauge->addNeedle(70);
    needle_speed->setLabel(lab);
    needle_speed->setColor(Qt::black);
    needle_speed->setValueRange(0, 500);
    QcBackgroundItem *bkg3 = ui->Speed_Gauge->addBackground(7);
    bkg3->clearrColors();
    bkg3->addColor(0.1,QColor(37, 37, 37));
    bkg3->addColor(1.0,QColor(37, 37, 37));
    ui->Speed_Gauge->addGlass(88);

    // TORQUE GAUGE
    // QcGgaugeWidget *torque_gauge = new QcGaugeWidget();
    ui->Torque_Gauge->addBackground(99);
    QcBackgroundItem *bkg4 = ui->Torque_Gauge->addBackground(98);
    bkg4->clearrColors();
    bkg4->addColor(0.1,QColor(37, 37, 37));
    bkg4->addColor(1.0,QColor(37, 37, 37));

    QcBackgroundItem *bkg5 = ui->Torque_Gauge->addBackground(88);
    bkg5->clearrColors();
    bkg5->addColor(0.1,QColor(0, 127, 204));
    bkg5->addColor(1.0,QColor(0, 127, 204));

    ui->Torque_Gauge->addArc(60);

    QcDegreesItem* degree_torque = ui->Torque_Gauge->addDegrees(98);
    degree_torque->setValueRange(0, 160);
    degree_torque->setStep(20);

    ui->Torque_Gauge->addColorBand(55);

    QcValuesItem* value_torque = ui->Torque_Gauge->addValues(75);
    value_torque->setValueRange(0, 160);
    value_torque->setStep(20);

    ui->Torque_Gauge->addLabel(70)->setText("Nm");
    QcLabelItem *lab_torque = ui->Torque_Gauge->addLabel(40);
    lab_torque->setText("0");
    needle_torque = ui->Torque_Gauge->addNeedle(70);
    needle_torque->setLabel(lab_torque);
    needle_torque->setColor(Qt::black);
    needle_torque->setValueRange(0, 160);
    QcBackgroundItem *bkg6 = ui->Torque_Gauge->addBackground(7);
    bkg6->clearrColors();
    bkg6->addColor(0.1,QColor(37, 37, 37));
    bkg6->addColor(1.0,QColor(37, 37, 37));
    ui->Torque_Gauge->addGlass(88);

    // ui->horizontalLayout_20->addWidget(torque_gauge);
}

/**
 * @brief MainWindow::Các hàm clicked: Lưu thao tác người dùng
 */
void MainWindow::on_History_Data_Button_clicked()
{
    Plot_History_Data_To_Graph();
}

void MainWindow::on_Stream_Data_Button_clicked()
{
    Debug_Receive_Data("STREAM DATA BUTTON CLICKED");
}


void MainWindow::on_Realtime_Button_clicked()
{
    Debug_Receive_Data("REALTIME DATA BUTTON CLICKED");
}


void MainWindow::on_speed_checked_clicked()
{
    Debug_Receive_Data("SPEED BUTTON CLICKED");
}


void MainWindow::on_torque_checked_clicked()
{
    Debug_Receive_Data("TORQUE BUTTON CLICKED");
}


void MainWindow::on_voltage_checked_clicked()
{
    Debug_Receive_Data("VOLTAGE BUTTON CLICKED");
}


void MainWindow::on_current_checked_clicked()
{
    Debug_Receive_Data("CURRENT BUTTON CLICKED");
}

///////////////////////////////////////////////////// Các hàm tính năng của Timeline //////////////////////////////////////////////////////////
void MainWindow::Browse_Files()
{
    // Mở browse để chọn file cần load;
    QString file_timeline_name = QFileDialog::getOpenFileName(this, tr("Open Text File"),
                                                              "D:/Kim_Huy/Office/Word/DATN/Test_Bench_Tool_2_Ver2",
                                                              tr("Text files (*.txt);;All files (*.*)"));
    if (!file_timeline_name.isEmpty())
    {
        ui->File_Name->setText(file_timeline_name);
    }
}

void MainWindow::on_Browse_Button_clicked()
{
    Browse_Files();     // Mở Browse mỗi lần click
}

void MainWindow::on_Load_Data_Button_clicked()
{
    QVector <double> speed_values;
    QVector <double> torque_values;
    QVector <double> motor_voltage_values;
    QVector <double> gen_voltage_values;
    QVector <double> motor_current_values;
    QVector <double> gen_current_values;
    QVector <double> times;

    // Mở File để lấy dữ liệu
    // qDebug() << ui->File_Name->text();
    QFile file_timeline(ui->File_Name->text());
    // Kiểm tra file có đang mở ở chế độ khác không
    if (file_timeline.isOpen())
        file_timeline.close();
    // Mở file ở chế độ đọc
    file_timeline.open(QIODevice::ReadOnly);
    // Kiểm tra mở thành công hay không trước khi đọc
    if (file_timeline.isOpen())
    {
        // Kiểm tra file có dữ liệu hay không mới thực hiện xử lí
        if (file_timeline.size() > 0)
        {
            double last_test_time = 0.000;
            // qDebug() << "File timeline opens";
            // Xử lí dữ liệu đọc từ file
            while (file_timeline.atEnd() == false)
            {
                // qDebug() << "File co data";
                QString line = file_timeline.readLine();       // Đọc từng dòng của file
                line = line.trimmed();         // Bỏ \r và \n
                line.push_back('/');           // Thêm / để đọc giá trị cuối
                QVector <QString> data_from_file;

                // Xử lí dữ liệu đọc từ line để lấy giá trị
                int first = 0;
                while (first < line.length())
                {
                    int second = first;
                    while (line[second] != '/')
                        second++;

                    int length_data = second - first;
                    QString data = line.mid(first, length_data);
                    data_from_file.push_back(data);

                    // qDebug() << first << second << data << line.length();
                    first = second + 1;
                }

                // Lưu dữ liệu đọc từ file
                speed_values.push_back(data_from_file[0].toDouble());
                torque_values.push_back(data_from_file[1].toDouble());
                motor_voltage_values.push_back(data_from_file[2].toDouble());
                gen_voltage_values.push_back(data_from_file[3].toDouble());
                motor_current_values.push_back(data_from_file[4].toDouble());
                gen_current_values.push_back(data_from_file[5].toDouble());
                times.push_back(data_from_file[6].toDouble());
            }

            // Lưu dữ liệu để thao tác với Play, Pause, Timeline Slider
            speed_timeline = speed_values;
            torque_timeline = torque_values;
            motor_voltage_timeline = motor_voltage_values;
            gen_voltage_timeline = gen_voltage_values;
            motor_current_timeline = motor_current_values;
            gen_current_timeline = gen_current_values;
            // Cập nhật times đối với nhiều lần test trở lên
            for (int index = 1; index < times.size(); index++)
            {
                if (times[index] == 0)
                    last_test_time = times[index - 1] + 0.001;
                // qDebug() << times[index] << last_test_time;
                times[index] += last_test_time;
            }
            times_data_timeline = times;
            // qDebug() << times_data_timeline;
            // Cập nhật load file thành công
            loaded = true;

            // Load liệu lên timeline
            ui->graph_timeline->graph(0)->setData(times, speed_values);
            ui->graph_timeline->graph(1)->setData(times, torque_values);
            ui->graph_timeline->graph(2)->setData(times, motor_voltage_values);
            ui->graph_timeline->graph(3)->setData(times, gen_voltage_values);
            ui->graph_timeline->graph(4)->setData(times, motor_current_values);
            ui->graph_timeline->graph(5)->setData(times, gen_current_values);

            // Scale trục Y
            double min_value_y_asix_left = std::numeric_limits<double>::infinity();
            double max_value_y_asix_left = -std::numeric_limits<double>::infinity();

            for (int index = 0; index < ui->graph_timeline->graphCount(); index++)
            {
                QCPGraph *current_graph = ui->graph_timeline->graph(index);

                if (!current_graph || current_graph->dataCount() == 0)      // Nếu graph trống hoặc graph ko có dữ liệu
                    continue;

                for (int current = 0; current < current_graph->dataCount(); current++)
                {
                    min_value_y_asix_left = std::min(min_value_y_asix_left, current_graph->dataMainValue(current));
                    max_value_y_asix_left = std::max(max_value_y_asix_left, current_graph->dataMainValue(current));
                }
            }

            // Thêm khoảng hở (padding) trên và dưới (10% phạm vi dữ liệu)
            double padding = (max_value_y_asix_left - min_value_y_asix_left) * 0.1;
            if (padding < 1.00)
                padding = 1.00;

            ui->graph_timeline->yAxis->setRange(min_value_y_asix_left - padding, max_value_y_asix_left + padding);

            ui->graph_timeline->replot();
        }
    }
}

void MainWindow::Update_Value_Timeline(int index)
{
    ui->speed_text_timeline->setText(QString::number(speed_timeline[index], 'f', 0));
    ui->torque_text_timeline->setText(QString::number(torque_timeline[index], 'f', 0));
    ui->driver_vol_text_timeline->setText(QString::number(motor_voltage_timeline[index], 'f', 2));
    ui->gen_vol_text_timeline->setText(QString::number(gen_voltage_timeline[index], 'f', 2));
    ui->motor_cur_text_timeline->setText(QString::number(motor_current_timeline[index], 'f', 2));
    ui->gen_cur_text_timeline->setText(QString::number(gen_current_timeline[index], 'f', 2));
}

void MainWindow::Update_Graph_Timeline(int index)
{
    if (!cursor)
        return;

    // Lấy min/max trục Y
    double y_asix_min = ui->graph_timeline->yAxis->range().lower;
    double y_asix_max = ui->graph_timeline->yAxis->range().upper;

    // qDebug() << y_asix_min << y_asix_max;

    // Update cursor
    cursor->start->setCoords(times_data_timeline[index], y_asix_min);
    cursor->end->setCoords(times_data_timeline[index], y_asix_max);
    ui->graph_timeline->xAxis->setRange(times_data_timeline[index] + 0.2, 8, Qt::AlignRight);
    ui->graph_timeline->replot(QCustomPlot::rpQueuedReplot);

    // Update cursor text
    cursor_text->setText("t = " + QString::number(times_data_timeline[index]));
    cursor_text->position->setCoords(times_data_timeline[index] - 0.02, y_asix_max);
}

long MainWindow::Mapping_Index_Timeline_To_Timeline_Slider(long value, long min_timeline_slider, long max_timeline_slider, long min_index, long max_index)
{
    long result = min_timeline_slider + ((value - min_index) * (max_timeline_slider - min_timeline_slider)) / (max_index - min_index);
    return result;
}

long MainWindow::Mapping_Timeline_Slider_To_Index_Timeline(long value, long min_timeline_slider, long max_timeline_slider, long min_index, long max_index)
{
    long result = min_index + ((value - min_timeline_slider) * (max_index - min_index)) / (max_timeline_slider - min_timeline_slider);
    return result;
}

void MainWindow::Update_Timeline_Slider(int index)
{
    long slider_value = Mapping_Index_Timeline_To_Timeline_Slider(index, 0, 1000, 0, times_data_timeline.size());
    // qDebug() << slider_value;
    ui->timing->setValue(slider_value);
}

void MainWindow::Run_Timeline()
{
    // File được load thì nút play mới có hiệu lực
    if (loaded)
    {
        // Kiểm tra nếu chạy tới cuối thì stop
        if (play_back_time_index >= times_data_timeline.size())
        {
            play_back_time_index = 0;
            timeline_timer->stop();
            return;
        }

        Update_Value_Timeline(play_back_time_index);
        Update_Graph_Timeline(play_back_time_index);
        Update_Timeline_Slider(play_back_time_index);

        // qDebug() << play_back_time_index;
        play_back_time_index++;
    }
}

void MainWindow::on_play_timeline_button_clicked()
{
    // Chỉ được phép chạy khi đã load file dữ liệu
    if (loaded && !timeline_timer->isActive())
        timeline_timer->start(5);
}


void MainWindow::on_pause_timeline_button_clicked()
{
    timeline_timer->stop();
}


void MainWindow::on_timing_sliderPressed()
{
    // Ngưng Timer để tua đến vị trí khác
    timeline_timer->stop();
}

void MainWindow::on_timing_sliderReleased()
{
    if (loaded)
    {
        // Lấy giá trị vừa mới tua
        int new_slider_timeline_value = ui->timing->value();
        int new_play_back_timeline_index = Mapping_Timeline_Slider_To_Index_Timeline(new_slider_timeline_value, 0, 1000, 0, times_data_timeline.size());

        // Update giá trị vừa tua đến
        play_back_time_index = new_play_back_timeline_index;

        Update_Value_Timeline(play_back_time_index);
        Update_Graph_Timeline(play_back_time_index);
        ui->timing->setValue(new_slider_timeline_value);

        // Chạy timer
        // timeline_timer->start(5);
    }
}

int MainWindow::Find_Current_Position(const QVector<double> &data, const double &value)
{
    int left = 0;
    int right = data.size() - 1;
    while (left <= right)
    {
        int mid = (left + right) / 2;
        if (value == data[mid])
            return mid;
        else if (value < data[mid])
            right = mid - 1;
        else
            left = mid + 1;
    }

    return 0;
}

void MainWindow::on_Search_Button_clicked()
{
    // Khi ngưng play mới được search
    if (loaded && !timeline_timer->isActive())
    {
        // Tìm index theo giá trị search
        double search_value = ui->Search_Value_Text_Input->text().toDouble();
        int search_value_index = Find_Current_Position(times_data_timeline, search_value);
        // qDebug() << search_value << search_value_index;
        // qDebug() << times_data_timeline;

        // Update giá trị theo index vừa tìm được
        play_back_time_index = search_value_index;

        Update_Value_Timeline(play_back_time_index);
        Update_Graph_Timeline(play_back_time_index);
        Update_Timeline_Slider(play_back_time_index);
    }
}

void MainWindow::on_slow_down_button_clicked()
{
    if (loaded)
    {
        // Ngưng timer
        timeline_timer->stop();

        // Lùi 5 bước
        int backward_value = 5;
        if (play_back_time_index - backward_value < backward_value)
        {
            play_back_time_index = 0;
        }
        else
            play_back_time_index -= backward_value;

        // Chạy timer
        timeline_timer->start(5);
    }
}

void MainWindow::on_speed_up_button_clicked()
{
    if (loaded)
    {
        // Ngưng timer
        timeline_timer->stop();

        // Lùi 5 bước
        int up_value = 5;
        if (play_back_time_index - up_value < up_value)
        {
            play_back_time_index = times_data_timeline.size() - 1;
        }
        else
            play_back_time_index += up_value;

        // Chạy timer
        timeline_timer->start(5);
    }
}

