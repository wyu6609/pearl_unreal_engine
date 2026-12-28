#include "PearlViewer.h"
#include "Async/Async.h"
#include "Misc/Paths.h"

#if PLATFORM_WINDOWS
#include "Windows/WindowsHWrapper.h"
#include "Windows/AllowWindowsPlatformTypes.h"
#include <shlobj.h>
#include "Windows/HideWindowsPlatformTypes.h"
#endif

namespace
{
    FString SaveDocumentary(const FString& Source,FString Folder)
    {
#if PLATFORM_WINDOWS
        if(Folder.IsEmpty())
        {
            PWSTR Downloads=nullptr;
            const HRESULT Status=SHGetKnownFolderPath(FOLDERID_Downloads,KF_FLAG_CREATE,nullptr,&Downloads);
            if(SUCCEEDED(Status) && Downloads) Folder=Downloads;
            CoTaskMemFree(Downloads);
        }
        if(Folder.IsEmpty()) return {};
        FPaths::MakePlatformFilename(Folder);
        // Copy beside the destination first. A canceled or failed download
        // never leaves an incomplete MP4 and cannot replace an existing file.
        FString Temp=Folder/(FGuid::NewGuid().ToString()+TEXT(".partial"));
        FPaths::MakePlatformFilename(Temp);
        if(!::CopyFileW(*Source,*Temp,true)) return {};
        for(int32 I=0;I<1000;++I)
        {
            const FString Suffix=I==0?FString():FString::Printf(TEXT(" (%d)"),I);
            FString Target=Folder/(TEXT("Toyota-RAV4-XA50")+Suffix+TEXT(".mp4"));
            FPaths::MakePlatformFilename(Target);
            if(::MoveFileW(*Temp,*Target)) return Target;
            const auto Error=::GetLastError();
            if(Error!=ERROR_ALREADY_EXISTS && Error!=ERROR_FILE_EXISTS) break;
        }
        ::DeleteFileW(*Temp);
#endif
        return {};
    }
}

void APearlController::DownloadFilm()
{
    if(MovieCopy.IsValid()) return;
    FString Source=FPaths::ConvertRelativePathToFull(FPaths::ProjectDir()/TEXT("Docs/Toyota-RAV4-XA50.mp4"));
    FPaths::MakePlatformFilename(Source);
    // Automated checks must never populate a user's Downloads directory.
    const FString Output=PickCheck?CaptureDir:FString();
    MovieNoticeUntil=0.;
    MovieCopy=Async(EAsyncExecution::ThreadPool,[Source,Output](){ return SaveDocumentary(Source,Output); });
}

void APearlController::PollDownload()
{
    if(!MovieCopy.IsValid() || !MovieCopy.IsReady()) return;
    SavedMovie=MovieCopy.Get();
    MovieCopy=TFuture<FString>();
    MovieNoticeUntil=FPlatformTime::Seconds()+8.;
    if(SavedMovie.IsEmpty()) UE_LOG(LogTemp,Warning,TEXT("PEARL could not save the documentary"));
}
