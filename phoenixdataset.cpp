/******************************************************************************
 *
 * Project:  Phoenix Reader
 * Purpose:  GDAL driver for Phoenix (.phx) images, built as a GDAL plugin
 *           (gdal_Phoenix.so in GDAL_DRIVER_PATH).
 * Author:   Idan Peretz, tt8191711 (in-tree driver for GDAL 3.4, mibox 1.1.56);
 *           out-of-tree plugin port for GDAL 3.13.
 *
 * Note: ImagePhoenix reads the file with std::fstream, not through GDAL's VSI layer,
 * so only local / mounted (NFS) paths work, not /vsis3/ or /vsicurl/ (as in 1.1.56).
 *
 ****************************************************************************/

#include "PhoenixReader.h"
#include "cpl_port.h"
#include "gdal_pam.h"
#include <algorithm>
#include <string>

extern "C" void CPL_DLL GDALRegister_Phoenix(void);

class PhoenixRasterBand;

static const std::string PhoenixExtension = "phx";

/************************************************************************/
/*                           PhoenixDataset                             */
/************************************************************************/

class PhoenixDataset final : public GDALPamDataset
{
    friend class PhoenixRasterBand;

    ImagePhoenix *m_ImagePhoenix = nullptr;

  public:
    ~PhoenixDataset() override;
    int GetBlockSize();
    static GDALDataset *Open(GDALOpenInfo *);
    static int Identify(GDALOpenInfo *);
};

int PhoenixDataset::GetBlockSize()
{
    return m_ImagePhoenix->GetTileSize();
}

/************************************************************************/
/*                          PhoenixRasterBand                           */
/************************************************************************/

class PhoenixRasterBand final : public GDALPamRasterBand
{
    friend class PhoenixDataset;

    int nRecordSize;
    char *pszRecord;
    bool bBufferAllocFailed;

  public:
    PhoenixRasterBand(PhoenixDataset *, int);
    ~PhoenixRasterBand() override;

    CPLErr IReadBlock(int, int, void *) override;
};

PhoenixRasterBand::PhoenixRasterBand(PhoenixDataset *poDSIn, int nBandIn)
    : nRecordSize(poDSIn->GetBlockSize()), pszRecord(nullptr), bBufferAllocFailed(false)
{
    poDS = poDSIn;
    nBand = nBandIn;
    nBlockXSize = 1024;
    nBlockYSize = 1024;

    eDataType = GDT_Byte;
}

PhoenixRasterBand::~PhoenixRasterBand()
{
    VSIFree(pszRecord);
}

CPLErr PhoenixRasterBand::IReadBlock(int nBlockXOff, int nBlockYOff, void *pImage)
{
    PhoenixDataset *poGDS = static_cast<PhoenixDataset *>(poDS);

    poGDS->m_ImagePhoenix->ReadTile(nBlockXOff, nBlockYOff, static_cast<char *>(pImage));
    return CE_None;
}

/************************************************************************/
/*                           PhoenixDataset                             */
/************************************************************************/

PhoenixDataset::~PhoenixDataset()
{
    PhoenixDataset::FlushCache(true);
    delete m_ImagePhoenix;
}

int PhoenixDataset::Identify(GDALOpenInfo *poOpenInfo)
{
    const std::string fileName = poOpenInfo->pszFilename;
    const std::string fileExtension = fileName.substr(fileName.find_last_of('.') + 1);

    return fileExtension == PhoenixExtension ? TRUE : FALSE;
}

GDALDataset *PhoenixDataset::Open(GDALOpenInfo *poOpenInfo)
{
    if (!Identify(poOpenInfo))
        return nullptr;

    if (poOpenInfo->eAccess == GA_Update)
    {
        CPLError(CE_Failure, CPLE_NotSupported, "The Phoenix Driver does not support updates");
        return nullptr;
    }

    if (poOpenInfo->fpL == nullptr)
        return nullptr;

    PhoenixDataset *phoenix = new PhoenixDataset();
    ImagePhoenix *phoenixReader = new ImagePhoenix(poOpenInfo->pszFilename);

    phoenix->m_ImagePhoenix = phoenixReader;
    phoenix->nRasterXSize = phoenixReader->GetWidth();
    phoenix->nRasterYSize = phoenixReader->GetHeight();

    phoenix->SetBand(1, new PhoenixRasterBand(phoenix, 1));

    phoenix->SetDescription(poOpenInfo->pszFilename);
    phoenix->TryLoadXML();
    phoenix->oOvManager.Initialize(phoenix, poOpenInfo->pszFilename);

    return phoenix;
}

/************************************************************************/
/*                        GDALRegister_Phoenix()                        */
/*  GDAL loads gdal_Phoenix.so and calls GDALRegister_Phoenix().        */
/************************************************************************/

void GDALRegister_Phoenix()
{
    if (!GDAL_CHECK_VERSION("Phoenix"))
        return;
    if (GDALGetDriverByName("Phoenix") != nullptr)
        return;

    GDALDriver *phoenixDriver = new GDALDriver();

    phoenixDriver->SetDescription("Phoenix");
    phoenixDriver->SetMetadataItem(GDAL_DCAP_RASTER, "YES");
    phoenixDriver->SetMetadataItem(GDAL_DMD_LONGNAME, "Phoenix (.phx)");
    phoenixDriver->SetMetadataItem(GDAL_DMD_EXTENSION, "phx");
    phoenixDriver->SetMetadataItem(GDAL_DCAP_VIRTUALIO, "YES");

    phoenixDriver->pfnOpen = PhoenixDataset::Open;
    phoenixDriver->pfnIdentify = PhoenixDataset::Identify;

    GetGDALDriverManager()->RegisterDriver(phoenixDriver);
}
