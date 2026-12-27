using System.IO;

namespace GodotTools.Core
{
    public static class FileUtils
    {
        public static void SaveBackupCopy(string filePath)
        {
            string backupPathBase = filePath + ".old";
            string backupPath = backupPathBase;

            const int MaxAttempts = 5;
            int attempt = 1;

            while (File.Exists(backupPath) && attempt <= MaxAttempts)
            {
                backupPath = backupPathBase + "." + (attempt);
                attempt++;
            }

            if (attempt > MaxAttempts + 1)
            {
                // Overwrite the oldest one
                backupPath = backupPathBase;
            }

            File.Copy(filePath, backupPath, overwrite: true);
        }
    }
}
