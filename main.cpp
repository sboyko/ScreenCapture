#include "stdafx.h"
#include "capture.hpp"
#include <iostream>

#include <algorithm>
#include <gdiplus.h>
#include <cassert>


bool GetEncoderClsid(const WCHAR* format, CLSID* pClsid)
{
	UINT num = 0;   // number of image encoders
	UINT size = 0;  // size of the image encoder array in bytes

	auto status = Gdiplus::GetImageEncodersSize(&num, &size);
	if (size == 0 || status != Gdiplus::Status::Ok) {
		std::cout << "GetImageEncodersSize() fails \r\n";
		return false;
	}

	Gdiplus::ImageCodecInfo* pImageCodecInfo = (Gdiplus::ImageCodecInfo*)(malloc(size));
	if (pImageCodecInfo == NULL) {
		std::cout << "malloc(ImageCodecInfo) fails \r\n";
		return false;
	}

	status = Gdiplus::GetImageEncoders(num, size, pImageCodecInfo);
	if (status != Gdiplus::Status::Ok) {
		free(pImageCodecInfo);
		std::cout << "GetImageEncoders() fails \r\n";
		return false;
	}

	bool found = false;
	for (UINT j = 0; j < num; ++j) {
		if (wcscmp(pImageCodecInfo[j].MimeType, format) == 0) {
			*pClsid = pImageCodecInfo[j].Clsid;
			found = true;
			break;
		}
	}

	if (!found) {
		std::wcout << L"encoder '" << format << L"' not found \r\n";
	}

	free(pImageCodecInfo);
	return found;
}

// raw RGBA upside down array of your requested resolution
bool saveImage(const size_t width, const size_t height, const BYTE* b)
{
	const size_t stride = 4 * width;

	auto result = std::find_if(b, b + stride, [](const BYTE bt) { return bt != 0; });
	if (result == b + stride) { // means only nulls
		//std::cout << "empty image \r\n";
		return false;
	}

	CLSID encoderClsid;
	if (!GetEncoderClsid(L"image/png", &encoderClsid)) {
		assert(false);
		return false;
	}

	std::vector<BYTE> reversed(stride * height);
	for (size_t i = 0; i < height; ++i) {
		::memcpy(&reversed[i * stride], b + (height - i - 1) * stride, stride);
	}

	const auto bmp = new Gdiplus::Bitmap(width, height, stride, PixelFormat32bppARGB, &reversed[0]);
	if (bmp == nullptr) {
		std::cout << "Bitmap() fails \r\n";
		assert(false);
		return false;
	}

	const auto status = bmp->Save(L"test.png", &encoderClsid, NULL);
	if (status != Gdiplus::Status::Ok) {
		std::cout << "Bitmap.Save() fails \r\n";
		assert(false);
	}

	delete bmp;

	return (status == Gdiplus::Status::Ok);
}

bool publishToWeb()
{
	STARTUPINFO si{ sizeof(STARTUPINFO) };
	si.dwFlags = STARTF_USESHOWWINDOW;
	si.wShowWindow = SW_HIDE;

	PROCESS_INFORMATION pi{ 0 };

	wchar_t buff[100] = { 0 };
	lstrcat(buff, L"publish.bat");

	if (!CreateProcess(NULL, buff, NULL, NULL, FALSE, NORMAL_PRIORITY_CLASS, NULL, NULL, &si, &pi)) {
		std::cout << "CreateProcess() fails \r\n";
		assert(false);
		return false;
	}

	if (!::CloseHandle(pi.hThread)) {
		std::cout << "CloseHandle(hThread) fails \r\n";
		assert(false);
	}
	::WaitForSingleObject(pi.hProcess, 15000);

	DWORD exitCode = STILL_ACTIVE;
	if (!::GetExitCodeProcess(pi.hProcess, &exitCode) || exitCode == STILL_ACTIVE) {
		std::cout << "publish process still active \r\n";
		assert(false);
		::TerminateProcess(pi.hProcess, -1);
	}

	if (!::CloseHandle(pi.hProcess)) {
		std::cout << "CloseHandle(hProcess) fails \r\n";
		assert(false);
	}

	return true;
}

int wmain()
{
	// https://www.codeproject.com/Articles/5256890/ScreenCapture-Single-Header-DirectX-Library-with-H
	//

	HRESULT hr = CoInitializeEx(0, COINIT_APARTMENTTHREADED);
	if (FAILED(hr)) {
		std::cout << "CoInitializeEx() fails \r\n";
		return -1;
	}
	
	hr = MFStartup(MF_VERSION);
	if (FAILED(hr)) {
		std::cout << "MFStartup() fails \r\n";
		return -1;
	}

	DESKTOPCAPTUREPARAMS dp;
	dp.Cursor = 0;
	// To Video
	dp.VIDEO_ENCODING_FORMAT = MFVideoFormat_HEVC;
	dp.f = L"capture.mp4";

	// To Stream
	/*
	dp.f = L"";
	dp.PrepareAttributes = [](IMFAttributes* attrs)
	{
		attrs->SetGUID(MF_TRANSCODE_CONTAINERTYPE, MFTranscodeContainerType_ASF);
	};
	dp.Streamer = [](const BYTE* b,size_t sz,void* cb)
	{
		FILE* fp = 0;
		_wfopen_s(&fp, L"capture.asf", L"a+b");
		fwrite(b, 1, sz, fp);
		fclose(fp);

		::OutputDebugString(L"write \n");
		return S_OK;
	};
	*/
	
	// To callback frame
	///*
	dp.f = L"";
	dp.HasAudio = 0;
	dp.HasVideo = 1;
	dp.Framer = [&dp](const BYTE* b, size_t sz,void* cb)
	{
		if (dp.width * dp.height * 4 == sz && sz > 0) {
			if (!saveImage(dp.width, dp.height, b)) {
				return S_FALSE; // continue
			}
			//::OutputDebugString(L"write \n");
			
			publishToWeb();
			::Sleep(200);

			//return S_OK; // break
		}
		return S_FALSE; // continue
	};
	//*/

	ULONG_PTR m_gdiplusToken;
	Gdiplus::GdiplusStartupInput gdiplusStartupInput = NULL;
	if (Gdiplus::GdiplusStartup(&m_gdiplusToken, &gdiplusStartupInput, NULL) != Gdiplus::Ok) {
		std::cout << "GdiplusStartup() fails \r\n";
	}

	while (true) {
		std::cout << "== Start capturing screen ... \r\n";
		dp.EndMS = 0; // runs forever
		const auto result = DesktopCapture(dp);
		//ShellExecute(0, L"open", L"capture.mp4", 0, 0, SW_SHOWNORMAL);
		std::cout << "Done: " << result << " \r\n";

		::Sleep(2000);
	}

	Gdiplus::GdiplusShutdown(m_gdiplusToken);

	return 0;
}

