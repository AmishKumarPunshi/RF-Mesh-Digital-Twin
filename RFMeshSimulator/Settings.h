#pragma once
#include <afxwin.h>
#include "Campus.h"
bool settings(CWnd* owner,rf::Config& config);
bool readNumber(CWnd& dialog,int id,double low,double high,bool integer,double& value);
