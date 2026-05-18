#include "datastructure.h"


/**
 * @brief DataStructure::DataStructure: Hàm khởi tạo
 */
DataStructure::DataStructure()
{
    //Sensored data
    BatVolt = 0.00;
    GenVolt = 0.00;
    BatCur = 0.00;
    GenVolt = 0.00;
    RPMValue = 0.00;
    TorqueValue = 0.00;

    //Sensor parameters setting
    DiscValue = 0;
    CurSenValue = 0.00;
    TorqueSenValue = 0.00;

    DiscValue_UI = 0;
    CurSenValue_UI = 0.00;
    TorqueSenValue_UI = 0.00;

    //Throttle voltage setting
    ThrottleLowProtectValue = 0.00;     //lowest voltage STM32
    ThrottleHighProtectValue = 3;       //highest voltage STM32

    ThrottleLowProtectValue_UI = 0.00;
    ThrottleHighProtectValue_UI = 3;

    //Check alive
    AliveCount = 0.00;
    //Check write setup successfully
    SetupWriteSuccess = 0;

    // Khởi tạo các hệ số alpha cho EMA filter của speed và torque
    speed_filter.setAlpha(0.15);
    torque_filter.setAlpha(0.15);
}


//////////////////////////////////////////////////////Các hàm tạo khung dữ liệu//////////////////////////////////////////////////////////////////////

/**
 * @brief DataStructure::Request_Connect: Hàm tạo khung yêu cầu kết nối serial
 * @return
 */
QByteArray DataStructure::Request_Connect()
{
    QByteArray DataArray;
    DataArray.append(COMM_CONFIRM_CONNECT);
    return PacketData(DataArray);
}


/**
 * @brief DataStructure::Maintain_Connect: Hàm tạo khung duy trì kết nối serial
 * @return
 */
QByteArray DataStructure::Maintain_Connect()
{
    QByteArray DataArray;
    DataArray.append(COMM_MAINTAIN_CONNECT);
    return PacketData(DataArray);
}


/**
 * @brief DataStructure::Request_Disconnect: Hàm tạo khung yêu cầu kết nối serial
 * @return
 */
QByteArray DataStructure::Request_Disconnect()
{
    QByteArray DataArray;
    DataArray.append(COMM_CONFIRM_DISCONNECT);
    return PacketData(DataArray);
}


/**
 * @brief DataStructure::Set_Throttle: Hàm tạo khung set giá trị tay ga
 * @param ThrottleValue
 * @return
 */
QByteArray DataStructure::Set_Throttle(int ThrottleValue)
{
    QByteArray DataArray;
    DataArray.append(COMM_SET_THROTTLE);
    //Big Edian -> Little Edian
    DataArray.append((char)(ThrottleValue >> 24 & 0xFF));
    DataArray.append((char)(ThrottleValue >> 16 & 0xFF));
    DataArray.append((char)(ThrottleValue >> 8 & 0xFF));
    DataArray.append((char)(ThrottleValue & 0xFF));

    return PacketData(DataArray);
}


/**
 * @brief DataStructure::Set_Load: Hàm tạo khung bật/tắt và set mức tải
 * @param LoadOnLoadLevel
 * @return
 */
QByteArray DataStructure::Set_Load(uint8_t LoadOn, uint8_t LoadLevel)
{
    QByteArray DataArray;
    DataArray.append(COMM_SET_LOAD);
    //Giá trị Load On/Off và Load Level
    DataArray.append(LoadOn);
    DataArray.append(LoadLevel);
    return PacketData(DataArray);
}


/**
 * @brief DataStructure::Get_Realtime_Data: Hàm tạo khung yêu cầu dữ liệu real-time
 * @return
 */
QByteArray DataStructure::Get_Realtime_Data()
{
    QByteArray DataArray;
    DataArray.append(COMM_GET_VALUES);
    return PacketData(DataArray);
}


/**
 * @brief DataStructure::Send_Setup_Value: Hàm tạo khung gửi dữ liệu Setup từ STM32
 * @param DiscValue
 * @param CurSenValue
 * @param TorqueSenValue
 * @param ThrottleLowProtectValue
 * @param ThrottleHighProtectValue
 * @return
 */
QByteArray DataStructure::Send_Setup_Value(uint16_t DiscValue, uint32_t CurSenValue, uint32_t TorqueSenValue,
                                         uint32_t ThrottleLowProtectValue, uint32_t ThrottleHighProtectValue)
{
    QByteArray DataArray;
    DataArray.append(COMM_WRITE_SETUP);

    /**
     * Big Edian -> Little Edian
     */
    //Thêm số răng đĩa tốc độ vào khung
    DataArray.append((char)(DiscValue >> 8 & 0xFF));
    DataArray.append((char)(DiscValue & 0xFF));

    //Thêm giá trị độ nhạy cảm biến dòng điện vào khung
    DataArray.append((char)(CurSenValue >> 24 & 0xFF));
    DataArray.append((char)(CurSenValue >> 16 & 0xFF));
    DataArray.append((char)(CurSenValue >> 8 & 0xFF));
    DataArray.append((char)(CurSenValue & 0xFF));

    //Thêm giá trị độ nhạy cảm biến torque vào khung
    DataArray.append((char)(TorqueSenValue >> 24 & 0xFF));
    DataArray.append((char)(TorqueSenValue >> 16 & 0xFF));
    DataArray.append((char)(TorqueSenValue >> 8 & 0xFF));
    DataArray.append((char)(TorqueSenValue & 0xFF));

    //Thêm giá trị bảo vệ mức thấp điện áp tay ga vào khung
    DataArray.append((char)(ThrottleLowProtectValue >> 24 & 0xFF));
    DataArray.append((char)(ThrottleLowProtectValue >> 16 & 0xFF));
    DataArray.append((char)(ThrottleLowProtectValue >> 8 & 0xFF));
    DataArray.append((char)(ThrottleLowProtectValue & 0xFF));

    //Thêm giá trị bảo vệ mức cao điện áp tay ga vào khung
    DataArray.append((char)(ThrottleHighProtectValue >> 24 & 0xFF));
    DataArray.append((char)(ThrottleHighProtectValue >> 16 & 0xFF));
    DataArray.append((char)(ThrottleHighProtectValue >> 8 & 0xFF));
    DataArray.append((char)(ThrottleHighProtectValue & 0xFF));

    return PacketData(DataArray);
}


/**
 * @brief DataStructure::Read_Setup_Value: Hàm tạo khung gửi yêu cầu đọc dữ liệu Setup từ STM32
 * @return
 */
QByteArray DataStructure::Read_Setup_Value()
{
    QByteArray DataArray;
    DataArray.append(COMM_READ_SETUP);
    return PacketData(DataArray);
}


/**
 * @brief DataStructure::PacketData: Đóng gói dữ liệu để gửi đi
 * @param data
 * @return
 */
QByteArray DataStructure::PacketData(QByteArray data)
{
    //Tạo mảng giữ dữ liệu để tạo khung
    QByteArray to_send;

    //Lấy size của data
    unsigned int datalength = data.size();

    //Đưa start byte và length byte vào mảng
    to_send.append((char)2);
    to_send.append((char)datalength);

    //Đưa các byte data vào mảng
    to_send.append(data);

    //Khởi tạo 2 byte CRC
    unsigned short crc = crc16((const unsigned char*)data.data(), datalength);

    //Đưa 2 byte CRC vào mảng
    to_send.append((char)(crc >> 8));
    to_send.append((char)(crc & 0xFF));

    //Đưa stop byte vào mảng
    to_send.append((char)3);

    emit Debug_Transmit_Data(to_send);

    return to_send;
}


//////////////////////////////////////////////////////Các hàm giải mã dữ liệu//////////////////////////////////////////////////////////////////////

/**
 * @brief DataStructure::Process_Data: Xử lý dữ liệu nhận về
 * @param data
 */
void DataStructure::Process_Data(QByteArray data)
{
    //Tạo mảng giữ dữ liệu để giữ dữ liệu của khung
    QByteArray processdata = data;

    //Lấy ID ra
    int id = processdata[2];
    // qDebug() << id;

    //Lấy giá trị độ dài
    int datalength = processdata[1];

    //Ép kiểu thành unsigned char để đồng bộ với hàm tính CRC (Vì hàm đó xài kiểu unsigned char)
    unsigned short crc_rx = ((unsigned char)data[datalength + 2 + 1] | ((unsigned char)data[datalength + 2]<<8));

    //Remove CRC, end byte trong frame
    processdata.remove(datalength + 2, 3);

    //Remove start byte và length byte trong frame
    processdata.remove(0, 2);

    //So sánh CRC tính ra từ dữ liệu và CRC nhận được
    unsigned short crc_cal = crc16((const unsigned char*)processdata.data(), datalength);


    /**
     * Giải mã phần dữ liệu
     **/
    if(crc_rx == crc_cal)
    {
        switch(id)
        {
            case COMM_CONFIRM_CONNECT:
                // qDebug() << "Receive ID 1";
                emit Check_Status(CONNECTED);
                break;

            case COMM_MAINTAIN_CONNECT:
                //Đếm lên khi nhận 1 khung xác nhận duy trì kết nối từ STM32
                if(AliveCount > 254) {AliveCount = 0;}
                AliveCount++;
                emit Send_Alive();
                break;

            case COMM_CONFIRM_DISCONNECT:
                break;

            case COMM_GET_VALUES:
                processdata.remove(0, 1);   //Xóa ID, còn giữ lại chỉ dữ liệu

                //Tốc độ động cơ
                RPMValue = PopDoubleData(processdata, 1e3);
                // RPMValue = speed_filter.filter(RPMValue);
                processdata.remove(0, 4);

                //Momen xoắn
                TorqueValue = PopDoubleData(processdata, 1e3);
                // TorqueValue = torque_filter.filter(TorqueValue);
                processdata.remove(0, 4);

                //Áp driver
                BatVolt = PopDoubleData(processdata, 1e3);
                processdata.remove(0, 4);

                //Áp máy phát
                GenVolt = PopDoubleData(processdata, 1e3);
                processdata.remove(0, 4);

                //Dòng động cơ
                BatCur = PopDoubleData(processdata, 1e3);
                processdata.remove(0, 4);

                //Dòng máy phát
                GenCur = PopDoubleData(processdata, 1e3);
                processdata.remove(0, 4);

                emit Check_Realtime_Data();
                break;

            case COMM_WRITE_SETUP:
                //Thay đổi thành TRUE khi nhận được khung xác nhận write setup thành công
                SetupWriteSuccess = TRUE;
                break;

            case COMM_READ_SETUP:
                processdata.remove(0, 1);   //Xóa ID, còn giữ lại chỉ dữ liệu

                //Giá trị đĩa tốc độ
                DiscValue_UI = (uint16_t)(PopInt32Data(processdata) / 1000);
                processdata.remove(0, 4);

                //Độ nhạy cảm biến dòng
                CurSenValue_UI = PopDoubleData(processdata, 1e3);
                processdata.remove(0, 4);

                //Độ nhạy cảm biến momen
                TorqueSenValue_UI = PopDoubleData(processdata, 1e3);
                processdata.remove(0, 4);

                //Bảo vệ mức thấp điện áp tay ga
                ThrottleLowProtectValue_UI = PopDoubleData(processdata, 1e3);
                processdata.remove(0, 4);

                //Bảo vệ mức cao điện áp tay ga
                ThrottleHighProtectValue_UI = PopDoubleData(processdata, 1e3);
                processdata.remove(0, 4);

                emit Update_Setup();
                break;
            }
    }
}


/**
 * @brief DataStructure::PopInt32Data: Lấy dữ liệu kiểu số nguyên 4 byte
 * @param data
 * @return
 */
uint32_t DataStructure::PopInt32Data(QByteArray data)
{
    //Dùng unsigned char khi dịch bit để không bị lỗi
    uint32_t res =	((unsigned char) data[3]) << 0 |
                   ((unsigned char) data[2]) << 8 |
                   ((unsigned char) data[1]) << 16 |
                   ((unsigned char) data[0]) << 24;

    data.remove(0, 4);
    return res;
}


/**
 * @brief DataStructure::PopInt16Data: Lấy dữ liệu kiểu số nguyên 2 byte
 * @param data
 * @param scale
 * @return
 */
uint16_t DataStructure::PopInt16Data(QByteArray data, int scale)
{
    //Dùng unsigned char khi dịch bit để không bị lỗi
    uint32_t res =	(((unsigned char) data[1]) << 0 | ((unsigned char) data[0]) << 8) / scale;
    data.remove(0, 2);
    return res;
}


/**
 * @brief DataStructure::PopDoubleData: Lấy dữ liệu kiểu số thực
 * @param data
 * @param scale
 * @return
 */
float DataStructure::PopDoubleData(QByteArray data, float scale)
{
    return (float)PopInt32Data(data) / scale;
}


/**
 * @brief DataStructure::crc16: Tạo CRC 16
 * @param buffer
 * @param length
 * @return
 */
unsigned short DataStructure::crc16(const unsigned char *buffer, unsigned int length)
{
    unsigned short cksum = 0;

    for (unsigned int i = 0; i < length; i++)
    {
        cksum = crc16_tab[(((cksum >> 8) ^ *buffer++) & 0xFF)] ^ (cksum << 8);
    }

    return cksum;
}

/**
 * @brief DataStructure::map
 * @param value
 * @param fromLow
 * @param fromHigh
 * @param toLow
 * @param toHigh
 * @return
 */
long DataStructure::map(long value, long fromLow, long fromHigh, long toLow, long toHigh)
{
    return toLow + ((value - fromLow) * (toHigh - toLow)) / (fromHigh - fromLow);
}



