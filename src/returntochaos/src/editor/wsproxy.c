/* 自動で作ったファイル（tools/gen_winspool.py）。本物の winspool.drv へ中継する */
#include <windows.h>

#define WS_N 257
static FARPROC g_ws[WS_N];

static const struct { const char *name; WORD ord; } g_wsname[WS_N] = {
    { NULL, 100 },
    { "ADVANCEDSETUPDIALOG", 101 },
    { "AdvancedSetupDialog", 102 },
    { "ConvertAnsiDevModeToUnicodeDevmode", 103 },
    { "ConvertUnicodeDevModeToAnsiDevmode", 104 },
    { "DEVICEMODE", 105 },
    { "DeviceMode", 106 },
    { "DocumentEvent", 107 },
    { "PerfClose", 108 },
    { "PerfCollect", 109 },
    { "PerfOpen", 110 },
    { "QueryColorProfile", 111 },
    { "QueryRemoteFonts", 112 },
    { "QuerySpoolMode", 113 },
    { "SetSplwow64AppCompat", 114 },
    { "SpoolerDevQueryPrintW", 115 },
    { "StartDocDlgW", 116 },
    { "AbortPrinter", 117 },
    { "AddFormA", 118 },
    { "AddFormW", 119 },
    { "AddJobA", 120 },
    { "AddJobW", 121 },
    { "AddMonitorA", 122 },
    { "AddMonitorW", 123 },
    { "AddPortA", 124 },
    { "AddPortExA", 125 },
    { "AddPortExW", 126 },
    { "AddPortW", 127 },
    { "AddPrintProcessorA", 128 },
    { "AddPrintProcessorW", 129 },
    { "AddPrintProvidorA", 130 },
    { "AddPrintProvidorW", 131 },
    { "AddPrinterA", 132 },
    { "AddPrinterConnection2A", 133 },
    { "AddPrinterConnection2W", 134 },
    { "AddPrinterConnectionA", 135 },
    { "AddPrinterConnectionW", 136 },
    { "AddPrinterDriverA", 137 },
    { "AddPrinterDriverExA", 138 },
    { "AddPrinterDriverExW", 139 },
    { "AddPrinterDriverW", 140 },
    { "AddPrinterW", 141 },
    { "AdvancedDocumentPropertiesA", 142 },
    { "AdvancedDocumentPropertiesW", 143 },
    { "ClosePrinter", 144 },
    { "CloseSpoolFileHandle", 145 },
    { "CommitSpoolData", 146 },
    { "ConfigurePortA", 147 },
    { "ConfigurePortW", 148 },
    { "ConnectToPrinterDlg", 149 },
    { "CorePrinterDriverInstalledA", 150 },
    { "CorePrinterDriverInstalledW", 151 },
    { "CreatePrintAsyncNotifyChannel", 152 },
    { "CreatePrinterIC", 153 },
    { "DEVICECAPABILITIES", 154 },
    { "DeleteFormA", 155 },
    { "DeleteFormW", 156 },
    { "DeleteJobNamedProperty", 157 },
    { "DeleteMonitorA", 158 },
    { "DeleteMonitorW", 159 },
    { "DeletePortA", 160 },
    { "DeletePortW", 161 },
    { "DeletePrintProcessorA", 162 },
    { "DeletePrintProcessorW", 163 },
    { "DeletePrintProvidorA", 164 },
    { "DeletePrintProvidorW", 165 },
    { "DeletePrinter", 166 },
    { "DeletePrinterConnectionA", 167 },
    { "DeletePrinterConnectionW", 168 },
    { "DeletePrinterDataA", 169 },
    { "DeletePrinterDataExA", 170 },
    { "DeletePrinterDataExW", 171 },
    { "DeletePrinterDataW", 172 },
    { "DeletePrinterDriverA", 173 },
    { "DeletePrinterDriverExA", 174 },
    { "DeletePrinterDriverExW", 175 },
    { "DeletePrinterDriverPackageA", 176 },
    { "DeletePrinterDriverPackageW", 177 },
    { "DeletePrinterDriverW", 178 },
    { "DeletePrinterIC", 179 },
    { "DeletePrinterKeyA", 180 },
    { "DeletePrinterKeyW", 181 },
    { "DevQueryPrint", 182 },
    { "DevQueryPrintEx", 183 },
    { "DeviceCapabilities", 184 },
    { "DeviceCapabilitiesA", 185 },
    { "DeviceCapabilitiesW", 186 },
    { "DevicePropertySheets", 187 },
    { "DocumentPropertiesA", 188 },
    { "DocumentPropertiesW", 189 },
    { "DocumentPropertySheets", 190 },
    { "EXTDEVICEMODE", 191 },
    { "EndDocPrinter", 192 },
    { "EndPagePrinter", 193 },
    { "EnumFormsA", 194 },
    { "EnumFormsW", 195 },
    { "EnumJobNamedProperties", 196 },
    { "EnumJobsA", 197 },
    { "EnumJobsW", 198 },
    { "EnumMonitorsA", 199 },
    { "EnumMonitorsW", 200 },
    { "GetDefaultPrinterA", 201 },
    { "SetDefaultPrinterA", 202 },
    { "GetDefaultPrinterW", 203 },
    { "SetDefaultPrinterW", 204 },
    { NULL, 205 },
    { NULL, 206 },
    { NULL, 207 },
    { NULL, 208 },
    { NULL, 209 },
    { NULL, 210 },
    { NULL, 211 },
    { NULL, 212 },
    { NULL, 213 },
    { NULL, 214 },
    { NULL, 215 },
    { NULL, 216 },
    { NULL, 217 },
    { NULL, 218 },
    { NULL, 219 },
    { NULL, 220 },
    { NULL, 221 },
    { NULL, 222 },
    { NULL, 223 },
    { NULL, 224 },
    { "EnumPortsA", 225 },
    { NULL, 226 },
    { NULL, 227 },
    { NULL, 228 },
    { NULL, 229 },
    { NULL, 230 },
    { NULL, 231 },
    { "EnumPortsW", 232 },
    { NULL, 233 },
    { NULL, 234 },
    { "EnumPrintProcessorDatatypesA", 235 },
    { "EnumPrintProcessorDatatypesW", 236 },
    { "EnumPrintProcessorsA", 237 },
    { "EnumPrintProcessorsW", 238 },
    { "EnumPrinterDataA", 239 },
    { "EnumPrinterDataExA", 240 },
    { "EnumPrinterDataExW", 241 },
    { "EnumPrinterDataW", 242 },
    { "EnumPrinterDriversA", 243 },
    { "EnumPrinterDriversW", 244 },
    { "EnumPrinterKeyA", 245 },
    { "EnumPrinterKeyW", 246 },
    { "EnumPrintersA", 247 },
    { "EnumPrintersW", 248 },
    { "ExtDeviceMode", 249 },
    { NULL, 250 },
    { NULL, 251 },
    { NULL, 252 },
    { NULL, 253 },
    { NULL, 254 },
    { NULL, 255 },
    { NULL, 256 },
    { NULL, 257 },
    { NULL, 258 },
    { NULL, 259 },
    { NULL, 260 },
    { NULL, 261 },
    { NULL, 262 },
    { "FindClosePrinterChangeNotification", 263 },
    { "FindFirstPrinterChangeNotification", 264 },
    { "FindNextPrinterChangeNotification", 265 },
    { "FlushPrinter", 266 },
    { "FreePrintNamedPropertyArray", 267 },
    { "FreePrintPropertyValue", 268 },
    { "FreePrinterNotifyInfo", 269 },
    { "GetCorePrinterDriversA", 270 },
    { "GetCorePrinterDriversW", 271 },
    { "GetFormA", 272 },
    { "GetFormW", 273 },
    { "GetJobA", 274 },
    { "GetJobNamedPropertyValue", 275 },
    { "GetJobW", 276 },
    { "GetPrintExecutionData", 277 },
    { "GetPrintOutputInfo", 278 },
    { "GetPrintProcessorDirectoryA", 279 },
    { "GetPrintProcessorDirectoryW", 280 },
    { "GetPrinterA", 281 },
    { "GetPrinterDataA", 282 },
    { "GetPrinterDataExA", 283 },
    { "GetPrinterDataExW", 284 },
    { "GetPrinterDataW", 285 },
    { "GetPrinterDriver2A", 286 },
    { "GetPrinterDriver2W", 287 },
    { "GetPrinterDriverA", 288 },
    { "GetPrinterDriverDirectoryA", 289 },
    { "GetPrinterDriverDirectoryW", 290 },
    { "GetPrinterDriverPackagePathA", 291 },
    { "GetPrinterDriverPackagePathW", 292 },
    { "GetPrinterDriverW", 293 },
    { "GetPrinterW", 294 },
    { "GetSpoolFileHandle", 295 },
    { "InstallPrinterDriverFromPackageA", 296 },
    { "InstallPrinterDriverFromPackageW", 297 },
    { "IsValidDevmodeA", 298 },
    { "IsValidDevmodeW", 299 },
    { "OpenPrinter2A", 300 },
    { "OpenPrinter2W", 301 },
    { "OpenPrinterA", 302 },
    { "OpenPrinterW", 303 },
    { "PlayGdiScriptOnPrinterIC", 304 },
    { "PrinterMessageBoxA", 305 },
    { "PrinterMessageBoxW", 306 },
    { "PrinterProperties", 307 },
    { "ReadPrinter", 308 },
    { "RegisterForPrintAsyncNotifications", 309 },
    { "ReportJobProcessingProgress", 310 },
    { "ResetPrinterA", 311 },
    { "ResetPrinterW", 312 },
    { "ScheduleJob", 313 },
    { "SeekPrinter", 314 },
    { "SetFormA", 315 },
    { "SetFormW", 316 },
    { "SetJobA", 317 },
    { "SetJobNamedProperty", 318 },
    { "SetJobW", 319 },
    { "SetPortA", 320 },
    { "SetPortW", 321 },
    { "SetPrinterA", 322 },
    { "SetPrinterDataA", 323 },
    { "SetPrinterDataExA", 324 },
    { "SetPrinterDataExW", 325 },
    { "SetPrinterDataW", 326 },
    { "SetPrinterW", 327 },
    { "SplDriverUnloadComplete", 328 },
    { "SpoolerPrinterEvent", 329 },
    { "StartDocDlgA", 330 },
    { "StartDocPrinterA", 331 },
    { "StartDocPrinterW", 332 },
    { "StartPagePrinter", 333 },
    { "UnRegisterForPrintAsyncNotifications", 334 },
    { "UploadPrinterDriverPackageA", 335 },
    { "UploadPrinterDriverPackageW", 336 },
    { "WaitForPrinterChange", 337 },
    { NULL, 338 },
    { NULL, 339 },
    { NULL, 340 },
    { "WritePrinter", 341 },
    { "XcvDataW", 342 },
    { NULL, 361 },
    { NULL, 362 },
    { NULL, 363 },
    { NULL, 364 },
    { NULL, 365 },
    { NULL, 367 },
    { NULL, 368 },
    { NULL, 400 },
    { NULL, 401 },
    { NULL, 402 },
    { NULL, 403 },
    { NULL, 404 },
    { NULL, 405 },
    { NULL, 406 },
};

__declspec(naked) void ws_0(void) { __asm jmp dword ptr [g_ws + 0] }
__declspec(naked) void ws_1(void) { __asm jmp dword ptr [g_ws + 4] }
__declspec(naked) void ws_2(void) { __asm jmp dword ptr [g_ws + 8] }
__declspec(naked) void ws_3(void) { __asm jmp dword ptr [g_ws + 12] }
__declspec(naked) void ws_4(void) { __asm jmp dword ptr [g_ws + 16] }
__declspec(naked) void ws_5(void) { __asm jmp dword ptr [g_ws + 20] }
__declspec(naked) void ws_6(void) { __asm jmp dword ptr [g_ws + 24] }
__declspec(naked) void ws_7(void) { __asm jmp dword ptr [g_ws + 28] }
__declspec(naked) void ws_8(void) { __asm jmp dword ptr [g_ws + 32] }
__declspec(naked) void ws_9(void) { __asm jmp dword ptr [g_ws + 36] }
__declspec(naked) void ws_10(void) { __asm jmp dword ptr [g_ws + 40] }
__declspec(naked) void ws_11(void) { __asm jmp dword ptr [g_ws + 44] }
__declspec(naked) void ws_12(void) { __asm jmp dword ptr [g_ws + 48] }
__declspec(naked) void ws_13(void) { __asm jmp dword ptr [g_ws + 52] }
__declspec(naked) void ws_14(void) { __asm jmp dword ptr [g_ws + 56] }
__declspec(naked) void ws_15(void) { __asm jmp dword ptr [g_ws + 60] }
__declspec(naked) void ws_16(void) { __asm jmp dword ptr [g_ws + 64] }
__declspec(naked) void ws_17(void) { __asm jmp dword ptr [g_ws + 68] }
__declspec(naked) void ws_18(void) { __asm jmp dword ptr [g_ws + 72] }
__declspec(naked) void ws_19(void) { __asm jmp dword ptr [g_ws + 76] }
__declspec(naked) void ws_20(void) { __asm jmp dword ptr [g_ws + 80] }
__declspec(naked) void ws_21(void) { __asm jmp dword ptr [g_ws + 84] }
__declspec(naked) void ws_22(void) { __asm jmp dword ptr [g_ws + 88] }
__declspec(naked) void ws_23(void) { __asm jmp dword ptr [g_ws + 92] }
__declspec(naked) void ws_24(void) { __asm jmp dword ptr [g_ws + 96] }
__declspec(naked) void ws_25(void) { __asm jmp dword ptr [g_ws + 100] }
__declspec(naked) void ws_26(void) { __asm jmp dword ptr [g_ws + 104] }
__declspec(naked) void ws_27(void) { __asm jmp dword ptr [g_ws + 108] }
__declspec(naked) void ws_28(void) { __asm jmp dword ptr [g_ws + 112] }
__declspec(naked) void ws_29(void) { __asm jmp dword ptr [g_ws + 116] }
__declspec(naked) void ws_30(void) { __asm jmp dword ptr [g_ws + 120] }
__declspec(naked) void ws_31(void) { __asm jmp dword ptr [g_ws + 124] }
__declspec(naked) void ws_32(void) { __asm jmp dword ptr [g_ws + 128] }
__declspec(naked) void ws_33(void) { __asm jmp dword ptr [g_ws + 132] }
__declspec(naked) void ws_34(void) { __asm jmp dword ptr [g_ws + 136] }
__declspec(naked) void ws_35(void) { __asm jmp dword ptr [g_ws + 140] }
__declspec(naked) void ws_36(void) { __asm jmp dword ptr [g_ws + 144] }
__declspec(naked) void ws_37(void) { __asm jmp dword ptr [g_ws + 148] }
__declspec(naked) void ws_38(void) { __asm jmp dword ptr [g_ws + 152] }
__declspec(naked) void ws_39(void) { __asm jmp dword ptr [g_ws + 156] }
__declspec(naked) void ws_40(void) { __asm jmp dword ptr [g_ws + 160] }
__declspec(naked) void ws_41(void) { __asm jmp dword ptr [g_ws + 164] }
__declspec(naked) void ws_42(void) { __asm jmp dword ptr [g_ws + 168] }
__declspec(naked) void ws_43(void) { __asm jmp dword ptr [g_ws + 172] }
__declspec(naked) void ws_44(void) { __asm jmp dword ptr [g_ws + 176] }
__declspec(naked) void ws_45(void) { __asm jmp dword ptr [g_ws + 180] }
__declspec(naked) void ws_46(void) { __asm jmp dword ptr [g_ws + 184] }
__declspec(naked) void ws_47(void) { __asm jmp dword ptr [g_ws + 188] }
__declspec(naked) void ws_48(void) { __asm jmp dword ptr [g_ws + 192] }
__declspec(naked) void ws_49(void) { __asm jmp dword ptr [g_ws + 196] }
__declspec(naked) void ws_50(void) { __asm jmp dword ptr [g_ws + 200] }
__declspec(naked) void ws_51(void) { __asm jmp dword ptr [g_ws + 204] }
__declspec(naked) void ws_52(void) { __asm jmp dword ptr [g_ws + 208] }
__declspec(naked) void ws_53(void) { __asm jmp dword ptr [g_ws + 212] }
__declspec(naked) void ws_54(void) { __asm jmp dword ptr [g_ws + 216] }
__declspec(naked) void ws_55(void) { __asm jmp dword ptr [g_ws + 220] }
__declspec(naked) void ws_56(void) { __asm jmp dword ptr [g_ws + 224] }
__declspec(naked) void ws_57(void) { __asm jmp dword ptr [g_ws + 228] }
__declspec(naked) void ws_58(void) { __asm jmp dword ptr [g_ws + 232] }
__declspec(naked) void ws_59(void) { __asm jmp dword ptr [g_ws + 236] }
__declspec(naked) void ws_60(void) { __asm jmp dword ptr [g_ws + 240] }
__declspec(naked) void ws_61(void) { __asm jmp dword ptr [g_ws + 244] }
__declspec(naked) void ws_62(void) { __asm jmp dword ptr [g_ws + 248] }
__declspec(naked) void ws_63(void) { __asm jmp dword ptr [g_ws + 252] }
__declspec(naked) void ws_64(void) { __asm jmp dword ptr [g_ws + 256] }
__declspec(naked) void ws_65(void) { __asm jmp dword ptr [g_ws + 260] }
__declspec(naked) void ws_66(void) { __asm jmp dword ptr [g_ws + 264] }
__declspec(naked) void ws_67(void) { __asm jmp dword ptr [g_ws + 268] }
__declspec(naked) void ws_68(void) { __asm jmp dword ptr [g_ws + 272] }
__declspec(naked) void ws_69(void) { __asm jmp dword ptr [g_ws + 276] }
__declspec(naked) void ws_70(void) { __asm jmp dword ptr [g_ws + 280] }
__declspec(naked) void ws_71(void) { __asm jmp dword ptr [g_ws + 284] }
__declspec(naked) void ws_72(void) { __asm jmp dword ptr [g_ws + 288] }
__declspec(naked) void ws_73(void) { __asm jmp dword ptr [g_ws + 292] }
__declspec(naked) void ws_74(void) { __asm jmp dword ptr [g_ws + 296] }
__declspec(naked) void ws_75(void) { __asm jmp dword ptr [g_ws + 300] }
__declspec(naked) void ws_76(void) { __asm jmp dword ptr [g_ws + 304] }
__declspec(naked) void ws_77(void) { __asm jmp dword ptr [g_ws + 308] }
__declspec(naked) void ws_78(void) { __asm jmp dword ptr [g_ws + 312] }
__declspec(naked) void ws_79(void) { __asm jmp dword ptr [g_ws + 316] }
__declspec(naked) void ws_80(void) { __asm jmp dword ptr [g_ws + 320] }
__declspec(naked) void ws_81(void) { __asm jmp dword ptr [g_ws + 324] }
__declspec(naked) void ws_82(void) { __asm jmp dword ptr [g_ws + 328] }
__declspec(naked) void ws_83(void) { __asm jmp dword ptr [g_ws + 332] }
__declspec(naked) void ws_84(void) { __asm jmp dword ptr [g_ws + 336] }
__declspec(naked) void ws_85(void) { __asm jmp dword ptr [g_ws + 340] }
__declspec(naked) void ws_86(void) { __asm jmp dword ptr [g_ws + 344] }
__declspec(naked) void ws_87(void) { __asm jmp dword ptr [g_ws + 348] }
__declspec(naked) void ws_88(void) { __asm jmp dword ptr [g_ws + 352] }
__declspec(naked) void ws_89(void) { __asm jmp dword ptr [g_ws + 356] }
__declspec(naked) void ws_90(void) { __asm jmp dword ptr [g_ws + 360] }
__declspec(naked) void ws_91(void) { __asm jmp dword ptr [g_ws + 364] }
__declspec(naked) void ws_92(void) { __asm jmp dword ptr [g_ws + 368] }
__declspec(naked) void ws_93(void) { __asm jmp dword ptr [g_ws + 372] }
__declspec(naked) void ws_94(void) { __asm jmp dword ptr [g_ws + 376] }
__declspec(naked) void ws_95(void) { __asm jmp dword ptr [g_ws + 380] }
__declspec(naked) void ws_96(void) { __asm jmp dword ptr [g_ws + 384] }
__declspec(naked) void ws_97(void) { __asm jmp dword ptr [g_ws + 388] }
__declspec(naked) void ws_98(void) { __asm jmp dword ptr [g_ws + 392] }
__declspec(naked) void ws_99(void) { __asm jmp dword ptr [g_ws + 396] }
__declspec(naked) void ws_100(void) { __asm jmp dword ptr [g_ws + 400] }
__declspec(naked) void ws_101(void) { __asm jmp dword ptr [g_ws + 404] }
__declspec(naked) void ws_102(void) { __asm jmp dword ptr [g_ws + 408] }
__declspec(naked) void ws_103(void) { __asm jmp dword ptr [g_ws + 412] }
__declspec(naked) void ws_104(void) { __asm jmp dword ptr [g_ws + 416] }
__declspec(naked) void ws_105(void) { __asm jmp dword ptr [g_ws + 420] }
__declspec(naked) void ws_106(void) { __asm jmp dword ptr [g_ws + 424] }
__declspec(naked) void ws_107(void) { __asm jmp dword ptr [g_ws + 428] }
__declspec(naked) void ws_108(void) { __asm jmp dword ptr [g_ws + 432] }
__declspec(naked) void ws_109(void) { __asm jmp dword ptr [g_ws + 436] }
__declspec(naked) void ws_110(void) { __asm jmp dword ptr [g_ws + 440] }
__declspec(naked) void ws_111(void) { __asm jmp dword ptr [g_ws + 444] }
__declspec(naked) void ws_112(void) { __asm jmp dword ptr [g_ws + 448] }
__declspec(naked) void ws_113(void) { __asm jmp dword ptr [g_ws + 452] }
__declspec(naked) void ws_114(void) { __asm jmp dword ptr [g_ws + 456] }
__declspec(naked) void ws_115(void) { __asm jmp dword ptr [g_ws + 460] }
__declspec(naked) void ws_116(void) { __asm jmp dword ptr [g_ws + 464] }
__declspec(naked) void ws_117(void) { __asm jmp dword ptr [g_ws + 468] }
__declspec(naked) void ws_118(void) { __asm jmp dword ptr [g_ws + 472] }
__declspec(naked) void ws_119(void) { __asm jmp dword ptr [g_ws + 476] }
__declspec(naked) void ws_120(void) { __asm jmp dword ptr [g_ws + 480] }
__declspec(naked) void ws_121(void) { __asm jmp dword ptr [g_ws + 484] }
__declspec(naked) void ws_122(void) { __asm jmp dword ptr [g_ws + 488] }
__declspec(naked) void ws_123(void) { __asm jmp dword ptr [g_ws + 492] }
__declspec(naked) void ws_124(void) { __asm jmp dword ptr [g_ws + 496] }
__declspec(naked) void ws_125(void) { __asm jmp dword ptr [g_ws + 500] }
__declspec(naked) void ws_126(void) { __asm jmp dword ptr [g_ws + 504] }
__declspec(naked) void ws_127(void) { __asm jmp dword ptr [g_ws + 508] }
__declspec(naked) void ws_128(void) { __asm jmp dword ptr [g_ws + 512] }
__declspec(naked) void ws_129(void) { __asm jmp dword ptr [g_ws + 516] }
__declspec(naked) void ws_130(void) { __asm jmp dword ptr [g_ws + 520] }
__declspec(naked) void ws_131(void) { __asm jmp dword ptr [g_ws + 524] }
__declspec(naked) void ws_132(void) { __asm jmp dword ptr [g_ws + 528] }
__declspec(naked) void ws_133(void) { __asm jmp dword ptr [g_ws + 532] }
__declspec(naked) void ws_134(void) { __asm jmp dword ptr [g_ws + 536] }
__declspec(naked) void ws_135(void) { __asm jmp dword ptr [g_ws + 540] }
__declspec(naked) void ws_136(void) { __asm jmp dword ptr [g_ws + 544] }
__declspec(naked) void ws_137(void) { __asm jmp dword ptr [g_ws + 548] }
__declspec(naked) void ws_138(void) { __asm jmp dword ptr [g_ws + 552] }
__declspec(naked) void ws_139(void) { __asm jmp dword ptr [g_ws + 556] }
__declspec(naked) void ws_140(void) { __asm jmp dword ptr [g_ws + 560] }
__declspec(naked) void ws_141(void) { __asm jmp dword ptr [g_ws + 564] }
__declspec(naked) void ws_142(void) { __asm jmp dword ptr [g_ws + 568] }
__declspec(naked) void ws_143(void) { __asm jmp dword ptr [g_ws + 572] }
__declspec(naked) void ws_144(void) { __asm jmp dword ptr [g_ws + 576] }
__declspec(naked) void ws_145(void) { __asm jmp dword ptr [g_ws + 580] }
__declspec(naked) void ws_146(void) { __asm jmp dword ptr [g_ws + 584] }
__declspec(naked) void ws_147(void) { __asm jmp dword ptr [g_ws + 588] }
__declspec(naked) void ws_148(void) { __asm jmp dword ptr [g_ws + 592] }
__declspec(naked) void ws_149(void) { __asm jmp dword ptr [g_ws + 596] }
__declspec(naked) void ws_150(void) { __asm jmp dword ptr [g_ws + 600] }
__declspec(naked) void ws_151(void) { __asm jmp dword ptr [g_ws + 604] }
__declspec(naked) void ws_152(void) { __asm jmp dword ptr [g_ws + 608] }
__declspec(naked) void ws_153(void) { __asm jmp dword ptr [g_ws + 612] }
__declspec(naked) void ws_154(void) { __asm jmp dword ptr [g_ws + 616] }
__declspec(naked) void ws_155(void) { __asm jmp dword ptr [g_ws + 620] }
__declspec(naked) void ws_156(void) { __asm jmp dword ptr [g_ws + 624] }
__declspec(naked) void ws_157(void) { __asm jmp dword ptr [g_ws + 628] }
__declspec(naked) void ws_158(void) { __asm jmp dword ptr [g_ws + 632] }
__declspec(naked) void ws_159(void) { __asm jmp dword ptr [g_ws + 636] }
__declspec(naked) void ws_160(void) { __asm jmp dword ptr [g_ws + 640] }
__declspec(naked) void ws_161(void) { __asm jmp dword ptr [g_ws + 644] }
__declspec(naked) void ws_162(void) { __asm jmp dword ptr [g_ws + 648] }
__declspec(naked) void ws_163(void) { __asm jmp dword ptr [g_ws + 652] }
__declspec(naked) void ws_164(void) { __asm jmp dword ptr [g_ws + 656] }
__declspec(naked) void ws_165(void) { __asm jmp dword ptr [g_ws + 660] }
__declspec(naked) void ws_166(void) { __asm jmp dword ptr [g_ws + 664] }
__declspec(naked) void ws_167(void) { __asm jmp dword ptr [g_ws + 668] }
__declspec(naked) void ws_168(void) { __asm jmp dword ptr [g_ws + 672] }
__declspec(naked) void ws_169(void) { __asm jmp dword ptr [g_ws + 676] }
__declspec(naked) void ws_170(void) { __asm jmp dword ptr [g_ws + 680] }
__declspec(naked) void ws_171(void) { __asm jmp dword ptr [g_ws + 684] }
__declspec(naked) void ws_172(void) { __asm jmp dword ptr [g_ws + 688] }
__declspec(naked) void ws_173(void) { __asm jmp dword ptr [g_ws + 692] }
__declspec(naked) void ws_174(void) { __asm jmp dword ptr [g_ws + 696] }
__declspec(naked) void ws_175(void) { __asm jmp dword ptr [g_ws + 700] }
__declspec(naked) void ws_176(void) { __asm jmp dword ptr [g_ws + 704] }
__declspec(naked) void ws_177(void) { __asm jmp dword ptr [g_ws + 708] }
__declspec(naked) void ws_178(void) { __asm jmp dword ptr [g_ws + 712] }
__declspec(naked) void ws_179(void) { __asm jmp dword ptr [g_ws + 716] }
__declspec(naked) void ws_180(void) { __asm jmp dword ptr [g_ws + 720] }
__declspec(naked) void ws_181(void) { __asm jmp dword ptr [g_ws + 724] }
__declspec(naked) void ws_182(void) { __asm jmp dword ptr [g_ws + 728] }
__declspec(naked) void ws_183(void) { __asm jmp dword ptr [g_ws + 732] }
__declspec(naked) void ws_184(void) { __asm jmp dword ptr [g_ws + 736] }
__declspec(naked) void ws_185(void) { __asm jmp dword ptr [g_ws + 740] }
__declspec(naked) void ws_186(void) { __asm jmp dword ptr [g_ws + 744] }
__declspec(naked) void ws_187(void) { __asm jmp dword ptr [g_ws + 748] }
__declspec(naked) void ws_188(void) { __asm jmp dword ptr [g_ws + 752] }
__declspec(naked) void ws_189(void) { __asm jmp dword ptr [g_ws + 756] }
__declspec(naked) void ws_190(void) { __asm jmp dword ptr [g_ws + 760] }
__declspec(naked) void ws_191(void) { __asm jmp dword ptr [g_ws + 764] }
__declspec(naked) void ws_192(void) { __asm jmp dword ptr [g_ws + 768] }
__declspec(naked) void ws_193(void) { __asm jmp dword ptr [g_ws + 772] }
__declspec(naked) void ws_194(void) { __asm jmp dword ptr [g_ws + 776] }
__declspec(naked) void ws_195(void) { __asm jmp dword ptr [g_ws + 780] }
__declspec(naked) void ws_196(void) { __asm jmp dword ptr [g_ws + 784] }
__declspec(naked) void ws_197(void) { __asm jmp dword ptr [g_ws + 788] }
__declspec(naked) void ws_198(void) { __asm jmp dword ptr [g_ws + 792] }
__declspec(naked) void ws_199(void) { __asm jmp dword ptr [g_ws + 796] }
__declspec(naked) void ws_200(void) { __asm jmp dword ptr [g_ws + 800] }
__declspec(naked) void ws_201(void) { __asm jmp dword ptr [g_ws + 804] }
__declspec(naked) void ws_202(void) { __asm jmp dword ptr [g_ws + 808] }
__declspec(naked) void ws_203(void) { __asm jmp dword ptr [g_ws + 812] }
__declspec(naked) void ws_204(void) { __asm jmp dword ptr [g_ws + 816] }
__declspec(naked) void ws_205(void) { __asm jmp dword ptr [g_ws + 820] }
__declspec(naked) void ws_206(void) { __asm jmp dword ptr [g_ws + 824] }
__declspec(naked) void ws_207(void) { __asm jmp dword ptr [g_ws + 828] }
__declspec(naked) void ws_208(void) { __asm jmp dword ptr [g_ws + 832] }
__declspec(naked) void ws_209(void) { __asm jmp dword ptr [g_ws + 836] }
__declspec(naked) void ws_210(void) { __asm jmp dword ptr [g_ws + 840] }
__declspec(naked) void ws_211(void) { __asm jmp dword ptr [g_ws + 844] }
__declspec(naked) void ws_212(void) { __asm jmp dword ptr [g_ws + 848] }
__declspec(naked) void ws_213(void) { __asm jmp dword ptr [g_ws + 852] }
__declspec(naked) void ws_214(void) { __asm jmp dword ptr [g_ws + 856] }
__declspec(naked) void ws_215(void) { __asm jmp dword ptr [g_ws + 860] }
__declspec(naked) void ws_216(void) { __asm jmp dword ptr [g_ws + 864] }
__declspec(naked) void ws_217(void) { __asm jmp dword ptr [g_ws + 868] }
__declspec(naked) void ws_218(void) { __asm jmp dword ptr [g_ws + 872] }
__declspec(naked) void ws_219(void) { __asm jmp dword ptr [g_ws + 876] }
__declspec(naked) void ws_220(void) { __asm jmp dword ptr [g_ws + 880] }
__declspec(naked) void ws_221(void) { __asm jmp dword ptr [g_ws + 884] }
__declspec(naked) void ws_222(void) { __asm jmp dword ptr [g_ws + 888] }
__declspec(naked) void ws_223(void) { __asm jmp dword ptr [g_ws + 892] }
__declspec(naked) void ws_224(void) { __asm jmp dword ptr [g_ws + 896] }
__declspec(naked) void ws_225(void) { __asm jmp dword ptr [g_ws + 900] }
__declspec(naked) void ws_226(void) { __asm jmp dword ptr [g_ws + 904] }
__declspec(naked) void ws_227(void) { __asm jmp dword ptr [g_ws + 908] }
__declspec(naked) void ws_228(void) { __asm jmp dword ptr [g_ws + 912] }
__declspec(naked) void ws_229(void) { __asm jmp dword ptr [g_ws + 916] }
__declspec(naked) void ws_230(void) { __asm jmp dword ptr [g_ws + 920] }
__declspec(naked) void ws_231(void) { __asm jmp dword ptr [g_ws + 924] }
__declspec(naked) void ws_232(void) { __asm jmp dword ptr [g_ws + 928] }
__declspec(naked) void ws_233(void) { __asm jmp dword ptr [g_ws + 932] }
__declspec(naked) void ws_234(void) { __asm jmp dword ptr [g_ws + 936] }
__declspec(naked) void ws_235(void) { __asm jmp dword ptr [g_ws + 940] }
__declspec(naked) void ws_236(void) { __asm jmp dword ptr [g_ws + 944] }
__declspec(naked) void ws_237(void) { __asm jmp dword ptr [g_ws + 948] }
__declspec(naked) void ws_238(void) { __asm jmp dword ptr [g_ws + 952] }
__declspec(naked) void ws_239(void) { __asm jmp dword ptr [g_ws + 956] }
__declspec(naked) void ws_240(void) { __asm jmp dword ptr [g_ws + 960] }
__declspec(naked) void ws_241(void) { __asm jmp dword ptr [g_ws + 964] }
__declspec(naked) void ws_242(void) { __asm jmp dword ptr [g_ws + 968] }
__declspec(naked) void ws_243(void) { __asm jmp dword ptr [g_ws + 972] }
__declspec(naked) void ws_244(void) { __asm jmp dword ptr [g_ws + 976] }
__declspec(naked) void ws_245(void) { __asm jmp dword ptr [g_ws + 980] }
__declspec(naked) void ws_246(void) { __asm jmp dword ptr [g_ws + 984] }
__declspec(naked) void ws_247(void) { __asm jmp dword ptr [g_ws + 988] }
__declspec(naked) void ws_248(void) { __asm jmp dword ptr [g_ws + 992] }
__declspec(naked) void ws_249(void) { __asm jmp dword ptr [g_ws + 996] }
__declspec(naked) void ws_250(void) { __asm jmp dword ptr [g_ws + 1000] }
__declspec(naked) void ws_251(void) { __asm jmp dword ptr [g_ws + 1004] }
__declspec(naked) void ws_252(void) { __asm jmp dword ptr [g_ws + 1008] }
__declspec(naked) void ws_253(void) { __asm jmp dword ptr [g_ws + 1012] }
__declspec(naked) void ws_254(void) { __asm jmp dword ptr [g_ws + 1016] }
__declspec(naked) void ws_255(void) { __asm jmp dword ptr [g_ws + 1020] }
__declspec(naked) void ws_256(void) { __asm jmp dword ptr [g_ws + 1024] }

/* 本物を読み込んで、中継先を埋める */
int ws_init(void)
{
    char path[MAX_PATH];
    HMODULE h;
    int i;
    UINT n = GetSystemDirectoryA(path, MAX_PATH - 16);
    if (!n || n >= MAX_PATH - 16) return 0;
    lstrcatA(path, "\\winspool.drv");
    h = LoadLibraryA(path);
    if (!h) return 0;
    for (i = 0; i < WS_N; i++)
        g_ws[i] = GetProcAddress(h, g_wsname[i].name ? g_wsname[i].name : (LPCSTR)(UINT_PTR)g_wsname[i].ord);
    return 1;
}
