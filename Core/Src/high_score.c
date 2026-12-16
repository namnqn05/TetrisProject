#include "high_score.h"
#include "main.h"

typedef struct
{
  uint32_t score;
  uint32_t check;
} ScoreRecord;

static const uint32_t score_sectors[] = {FLASH_SECTOR_22, FLASH_SECTOR_23};
extern const uint8_t __high_score_start[];
extern const uint8_t __high_score_end[];

static uint32_t high_score;
static uint32_t saved_high_score;
static uintptr_t free_score_slot[2];
static int active_score_sector;

static uintptr_t score_sector_start(int sector)
{
  uintptr_t start = (uintptr_t)__high_score_start;
  uintptr_t sector_size = ((uintptr_t)__high_score_end - start) / 2U;
  return start + sector * sector_size;
}

void HighScore_Load(void)
{
  for (int sector = 0; sector < 2; ++sector)
  {
    uintptr_t end = score_sector_start(sector + 1);
    free_score_slot[sector] = score_sector_start(sector);
    for (uintptr_t address = free_score_slot[sector]; address < end; address += sizeof(ScoreRecord))
    {
      ScoreRecord record = *(const volatile ScoreRecord *)address;
      if (record.score != UINT32_MAX || record.check != UINT32_MAX)
      {
        free_score_slot[sector] = address + sizeof(ScoreRecord);
      }
      if (record.score > high_score && record.check == ~record.score)
      {
        active_score_sector = sector;
        high_score = record.score;
      }
    }
  }
  saved_high_score = high_score;
}

void HighScore_Save(uint32_t score)
{
  if (score > high_score)
  {
    high_score = score;
  }
  if (high_score == saved_high_score || HAL_FLASH_Unlock() != HAL_OK)
  {
    return;
  }

  int sector = active_score_sector;
  __HAL_FLASH_CLEAR_FLAG(FLASH_FLAG_EOP | FLASH_FLAG_OPERR | FLASH_FLAG_WRPERR |
                         FLASH_FLAG_PGAERR | FLASH_FLAG_PGPERR | FLASH_FLAG_PGSERR);
  if (free_score_slot[sector] >= score_sector_start(sector + 1))
  {
    /* Reclaim the other sector while the current record remains readable. */
    sector = 1 - sector;
    FLASH_EraseInitTypeDef erase = {
      .TypeErase = FLASH_TYPEERASE_SECTORS, .Sector = score_sectors[sector],
      .NbSectors = 1, .VoltageRange = FLASH_VOLTAGE_RANGE_3
    };
    uint32_t erase_error;
    if (HAL_FLASHEx_Erase(&erase, &erase_error) != HAL_OK)
    {
      HAL_FLASH_Lock();
      return;
    }
    free_score_slot[sector] = score_sector_start(sector);
  }

  uintptr_t address = free_score_slot[sector];
  free_score_slot[sector] += sizeof(ScoreRecord);
  if (HAL_FLASH_Program(FLASH_TYPEPROGRAM_WORD, address, high_score) == HAL_OK &&
      HAL_FLASH_Program(FLASH_TYPEPROGRAM_WORD, address + sizeof(uint32_t), ~high_score) == HAL_OK)
  {
    active_score_sector = sector;
    saved_high_score = high_score;
  }
  HAL_FLASH_Lock();
}

uint32_t HighScore_Get(void)
{
  return high_score;
}
