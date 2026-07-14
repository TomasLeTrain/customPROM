// #include "Arduino.h"
#include "CmdStatus.h"
#include <cstdio>

CmdStatus::CmdStatus()
{
    clear();
}

void CmdStatus::clear()
{
    level = SL_NONE;
    message = "OK";
    for (int ix = 0; ix < MAX_VALUES; ix++)
    {
        values[ix].valType = VT_NONE;
    }
}

void CmdStatus::info(const char * msg)
{
    level = SL_INFO;
    message = msg;
}

void CmdStatus::error(const char * msg)
{
    level = SL_ERROR;
    message = msg;
}

void CmdStatus::setValueDec(int index, const char * label, long value)
{
    setLongValue(index, label, value, VT_DEC);
}

void CmdStatus::setValueHex(int index, const char * label, long value)
{
    setLongValue(index, label, value, VT_HEX);
}

void CmdStatus::setLongValue(int index, const char * label, long value, ValueType vt)
{
    if ((index >= 0) && (index < MAX_VALUES))
    {
        values[index].label = label;
        values[index].value = value;
        values[index].valType = vt;
    }
}

bool CmdStatus::isClear()
{
    return level == SL_NONE;
}

void CmdStatus::printStatus()
{
    if (level == SL_NONE)
    {
		printf("OK\r\n");
        return;
    }
    else if (level == SL_INFO)
    {
		printf("INFO: ");
    }
    else {
		printf("ERROR: ");
    }

	printf("%s", message);

    for (int ix = 0; ix < MAX_VALUES; ix++)
    {
        if (values[ix].valType != VT_NONE)
        {
			printf("  ");
			printf("%s", values[ix].label);
            printf(" = ");
            if (values[ix].valType == VT_DEC)
            {
				printf("%ld", values[ix].value);
            }
            else
            {
				printf("0x%.8lX", values[ix].value);
            }
        }
    }
	printf("\r\n");
}


