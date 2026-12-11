#include "win_tray_icon_loader.h"

#include <gdiplus.h>
#include <shlwapi.h>

#include <cstdint>
#include <memory>
#include <vector>

#include "../utils/win_encoding_utils.h"

namespace xue_hua_navite_system_tray {

WinTrayIconLoader::WinTrayIconLoader() {
  Gdiplus::GdiplusStartupInput gdiplus_startup_input;
  Gdiplus::GdiplusStartup(&gdiplus_token_, &gdiplus_startup_input, nullptr);
}

WinTrayIconLoader::~WinTrayIconLoader() {
  if (gdiplus_token_ != 0) {
    Gdiplus::GdiplusShutdown(gdiplus_token_);
    gdiplus_token_ = 0;
  }
}

std::wstring WinTrayIconLoader::ResolveFlutterAssetPath(
    const std::string &asset_path) const {
  wchar_t exe_path[MAX_PATH] = {0};
  GetModuleFileNameW(nullptr, exe_path, MAX_PATH);
  PathRemoveFileSpecW(exe_path);

  std::wstring rel = WinEncodingUtils::Utf8ToWide(asset_path);
  for (wchar_t &ch : rel) {
    if (ch == L'/') {
      ch = L'\\';
    }
  }

  std::wstring candidate =
      std::wstring(exe_path) + L"\\data\\flutter_assets\\" + rel;
  if (PathFileExistsW(candidate.c_str())) {
    return candidate;
  }
  return rel;
}

HICON WinTrayIconLoader::LoadHIconFromMap(const flutter::EncodableMap &icon_map,
                                          int target_size) const {
  std::string type =
      WinEncodingUtils::GetStringOrDefault(icon_map, "type", "asset");
  double custom_size =
      WinEncodingUtils::GetDoubleOrDefault(icon_map, "iconSize", 0.0);
  if (custom_size > 0.0) {
    target_size = static_cast<int>(custom_size);
  }

  if (type == "system") {
    std::string sys_name =
        WinEncodingUtils::GetStringOrDefault(icon_map, "systemName");
    LPCWSTR resource_id = IDI_APPLICATION;
    if (sys_name == "info" || sys_name == "information") {
      resource_id = IDI_INFORMATION;
    } else if (sys_name == "warning" || sys_name == "exclamation") {
      resource_id = IDI_WARNING;
    } else if (sys_name == "error" || sys_name == "hand") {
      resource_id = IDI_ERROR;
    } else if (sys_name == "question") {
      resource_id = IDI_QUESTION;
    } else if (sys_name == "shield") {
      resource_id = IDI_SHIELD;
    }
    // Loading OEM system icons (hinst == nullptr) requires LR_SHARED; copy the
    // shared handle so the caller owns an independent HICON safe for DestroyIcon.
    HICON shared = static_cast<HICON>(LoadImageW(
        nullptr, resource_id, IMAGE_ICON, target_size, target_size, LR_SHARED));
    if (shared != nullptr) {
      return CopyIcon(shared);
    }
    return CopyIcon(LoadIconW(nullptr, resource_id));
  }

  if (type == "bytes") {
    const auto *bytes_val = WinEncodingUtils::FindMapValue(icon_map, "bytes");
    if (bytes_val &&
        std::holds_alternative<std::vector<uint8_t>>(*bytes_val)) {
      const auto &bytes = std::get<std::vector<uint8_t>>(*bytes_val);
      if (!bytes.empty()) {
        IStream *stream =
            SHCreateMemStream(bytes.data(), static_cast<UINT>(bytes.size()));
        if (stream != nullptr) {
          std::unique_ptr<Gdiplus::Bitmap> bmp(
              Gdiplus::Bitmap::FromStream(stream));
          stream->Release();
          if (bmp && bmp->GetLastStatus() == Gdiplus::Ok) {
            if (target_size > 0 &&
                (static_cast<int>(bmp->GetWidth()) != target_size ||
                 static_cast<int>(bmp->GetHeight()) != target_size)) {
              std::unique_ptr<Gdiplus::Bitmap> scaled(new Gdiplus::Bitmap(
                  target_size, target_size, PixelFormat32bppPARGB));
              if (scaled && scaled->GetLastStatus() == Gdiplus::Ok) {
                Gdiplus::Graphics graphics(scaled.get());
                graphics.SetInterpolationMode(
                    Gdiplus::InterpolationModeHighQualityBicubic);
                graphics.SetSmoothingMode(Gdiplus::SmoothingModeHighQuality);
                graphics.SetPixelOffsetMode(
                    Gdiplus::PixelOffsetModeHighQuality);
                graphics.Clear(Gdiplus::Color(0, 0, 0, 0));
                graphics.DrawImage(bmp.get(), 0, 0, target_size, target_size);
                HICON hicon = nullptr;
                scaled->GetHICON(&hicon);
                return hicon;
              }
            }
            HICON hicon = nullptr;
            bmp->GetHICON(&hicon);
            return hicon;
          }
        }
      }
    }
    return nullptr;
  }

  std::string raw_path = WinEncodingUtils::GetStringOrDefault(icon_map, "path");
  std::wstring file_path = (type == "asset")
                               ? ResolveFlutterAssetPath(raw_path)
                               : WinEncodingUtils::Utf8ToWide(raw_path);
  if (file_path.empty()) {
    return nullptr;
  }

  HICON direct_ico = static_cast<HICON>(LoadImageW(
      nullptr, file_path.c_str(), IMAGE_ICON, target_size, target_size,
      LR_LOADFROMFILE | LR_DEFAULTCOLOR));
  if (direct_ico != nullptr) {
    return direct_ico;
  }

  std::unique_ptr<Gdiplus::Bitmap> bmp(
      Gdiplus::Bitmap::FromFile(file_path.c_str()));
  if (bmp && bmp->GetLastStatus() == Gdiplus::Ok) {
    if (target_size > 0 &&
        (static_cast<int>(bmp->GetWidth()) != target_size ||
         static_cast<int>(bmp->GetHeight()) != target_size)) {
      std::unique_ptr<Gdiplus::Bitmap> scaled(new Gdiplus::Bitmap(
          target_size, target_size, PixelFormat32bppPARGB));
      if (scaled && scaled->GetLastStatus() == Gdiplus::Ok) {
        Gdiplus::Graphics graphics(scaled.get());
        graphics.SetInterpolationMode(
            Gdiplus::InterpolationModeHighQualityBicubic);
        graphics.SetSmoothingMode(Gdiplus::SmoothingModeHighQuality);
        graphics.SetPixelOffsetMode(Gdiplus::PixelOffsetModeHighQuality);
        graphics.Clear(Gdiplus::Color(0, 0, 0, 0));
        graphics.DrawImage(bmp.get(), 0, 0, target_size, target_size);
        HICON hicon = nullptr;
        scaled->GetHICON(&hicon);
        return hicon;
      }
    }
    HICON hicon = nullptr;
    bmp->GetHICON(&hicon);
    return hicon;
  }

  return nullptr;
}

HBITMAP WinTrayIconLoader::LoadHBitmapFromMap(
    const flutter::EncodableMap &icon_map, int target_size) const {
  if (target_size <= 0) {
    target_size = GetSystemMetrics(SM_CXMENUCHECK);
  }

  HICON hicon = LoadHIconFromMap(icon_map, target_size);
  if (hicon == nullptr) {
    return nullptr;
  }

  std::unique_ptr<Gdiplus::Bitmap> source(Gdiplus::Bitmap::FromHICON(hicon));
  DestroyIcon(hicon);
  if (!source || source->GetLastStatus() != Gdiplus::Ok) {
    return nullptr;
  }

  std::unique_ptr<Gdiplus::Bitmap> scaled(
      new Gdiplus::Bitmap(target_size, target_size, PixelFormat32bppPARGB));
  if (!scaled || scaled->GetLastStatus() != Gdiplus::Ok) {
    return nullptr;
  }

  {
    Gdiplus::Graphics graphics(scaled.get());
    graphics.SetInterpolationMode(Gdiplus::InterpolationModeHighQualityBicubic);
    graphics.SetSmoothingMode(Gdiplus::SmoothingModeHighQuality);
    graphics.SetPixelOffsetMode(Gdiplus::PixelOffsetModeHighQuality);
    graphics.Clear(Gdiplus::Color(0, 0, 0, 0));
    graphics.DrawImage(source.get(), 0, 0, target_size, target_size);
  }

  HBITMAP hbitmap = nullptr;
  scaled->GetHBITMAP(Gdiplus::Color(0, 0, 0, 0), &hbitmap);
  return hbitmap;
}

}  // namespace xue_hua_navite_system_tray
