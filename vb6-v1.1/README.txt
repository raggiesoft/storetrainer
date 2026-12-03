RAGGIESOFT STORETRAINER (CLASSIC RETRO EDITION v1.1)
----------------------------------------------------

Back in 1998, StoreTrainer was the very first program Michael P. Ragsdale ever started writing in Visual Basic 6.0. Although that original 1998 source code was lost long ago, Version 1.0 (2018-2020) was rebuilt by hand from memory in Visual Basic 6.0 inside a Windows 2000 Professional SP4 virtual machine.

Version 1.1 continues that authentic 32-bit Visual Basic 6.0 SP6 + ANSI NSIS (InstallSpiderUI) lineage for retro gaming PCs running Windows 95 (4.0.950) through Windows 11, while RaggieSoft StoreTrainer 2.0 provides a modern zero-dependency native edition with seamless automatic StoreFile migration.

COMMAND-LINE USAGE & EXPLORER INTEGRATION
-----------------------------------------
  TStore.exe /l "C:\Path\To\Game.stf"   -> Launches the game + trainer immediately and exits
  TStore.exe /g "C:\Path\To\Game.stf"   -> Launches ONLY the game (unassisted play, no trainer)
  TStore.exe /e "C:\Path\To\Game.stf"   -> Opens the StoreFile inside the StoreTrainer Editor
  Double-clicking any .stf file         -> Launches the game + trainer automatically

VERSION HISTORY (CLASSIC VB6 LINE)
----------------------------------
Version 1.1.0
 * Completed CheckCommandLine() supporting /l (silent launch), /g (play game only), /e (edit), and Explorer .stf context-menu verbs
 * Added "Play Game Only" button & Ctrl+G shortcut for playing without launching a trainer
 * Fixed working directory resolution (ChDir ParentFolder) preventing VB6 Error 76 on launch
 * Preserved multi-flag command-line switches (-windowed -novid) without wrapping extra quotes
 * Made "Trainer Launches Game" and "Launch Game First" mutually exclusive
 * Added configurable Launch Delay (0-30 seconds) and File -> Recent StoreFiles menu
 * Added named Win32 Mutex (RaggieSoft_StoreTrainer_Mutex) & RaggieSoft Launcher Registry integration
 * Explicit ANSI NSIS installer mode (Unicode false) with InstallSpiderUI & signed uninstaller/installers

Version 1.0.0 (2018-2020, Pre-AI Release)
 * Hand-written reconstruction from 1998 memory in Visual Basic 6.0 inside a Windows 2000 SP4 VM

WORK OF FICTION DISCLAIMER
--------------------------
While RaggieSoft StoreTrainer is a real desktop utility, all narrative characters, bands, biographies, universities (CPI, VDU, The Forgers, The Crucible), corporations (OmniCorp, Apex Records, Prairie Coachworks, Sainte-Claire), transit agencies (BRT, CVTA), legal filings, events, and LLC/Trust entities across RaggieSoft creative properties are works of fiction.
