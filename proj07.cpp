#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <sstream>
#include <iomanip>
#include <queue> // used for our page frame removal algorithm

using namespace std;

// our structure for a page table entry
struct PTE
{
  int P; // Present bit
  int M; // Modified bit 
  int A; // Access bit
  string frame; // what frame this entry is in 
  string dArea; // disk location
};

// strutcture to represent a process
struct Process
{
  string pid; // process id number
  int numberOfPages; // number of pages this process 
  vector<PTE> pageTable; // processes's associated page table
};

// function that converts hex string to integer
int hexToInt(const string& hexString)
{
  int result;
  stringstream ss;
  ss << hex << hexString;
  ss >> result;
  return result;
}

// converts integer to a hex string while having a fixed width
string hexConversion(int val, int width)
{
  stringstream ss;
  ss << setfill('0') << setw(width) << hex << uppercase << val;
  return ss.str();
}

// main function
int main(int argc, char* argv[])
{
  string iFile = ""; // input file
  string rFile = ""; // ram file
  string dFile = ""; // disk file
  bool debug = false; // debug flag

  // parsing for command-line arguments
  for (int i = 1; i < argc; i++)
  {
    string arg = argv[i];
    if (arg == "-input" && i + 1 < argc)
    {
      iFile = argv[++i];
    }
    else if (arg == "-ram" && i + 1 < argc)
    {
      rFile = argv[++i];
    }
    else if (arg == "-disk" && i + 1 < argc)
    {
      dFile = argv[++i];
    }
    else if (arg == "-debug")
    {
      debug = true;
    }
  }

  // check if input file is populated
  if (iFile == "")
  {
    cerr << "Input file is empty" << endl;
    return 1;
  }

  // initialize RAM
  vector<vector<string> > ram(8, vector<string>(16, "00"));
  // populate the ram if given ram file is populated
  if (rFile != "")
  {
    ifstream rfile(rFile);
    if (rfile.is_open())
    {
      string l, w;
      getline(rfile, l);
      getline(rfile, l);
      for (int i = 0; i < 8; i++)
      {
        rfile >> w;
        for (int j = 0; j < 16; j++)
        {
          rfile >> ram[i][j];
        }
      }
    }
    else
    {
      cerr << "Ram file is empty" << endl;
    }
  }

  // Initalize Disk
  vector<vector<string> > disk(32, vector<string>(16, "00"));

  // populate the disk if given disk file is populated
  if (dFile != "")
  {
    ifstream dfile(dFile);
    if (dfile.is_open())
    {
      string l, w;
      getline(dfile, l);
      getline(dfile, l);
      for (int i = 0; i < 32; i++)
      {
        dfile >> w;
        for (int j = 0; j < 16; j++)
        {
          dfile >> disk[i][j];
        }
      }
    }
    else
    {
      cerr << "Disk file is empty" << endl;
    }
  }

  // create infile from input file
  ifstream inFile(iFile);
  // check if it is valid
  if (!inFile.is_open()) 
  {
      cerr << "Input file could not be opened" << endl;
      return 1;
  } 


  // get all processes
  int nProcesses;
  inFile >> nProcesses;

  vector<Process> processes;

  // track available frames in both ram and disk
  vector<bool> ramFree(8, true);
  vector<bool> diskFree(32, true);

  // create queue for our page removal algorithm
  queue<int> fifoQ;

  // load all the processes and its associated page table
  for (int i = 0; i < nProcesses; i++)
  {
    Process p;
    inFile >> p.pid >> p.numberOfPages;

    string pageTableFile = "pageTable_" + p.pid + ".old";
    ifstream pageTable(pageTableFile);
    if (pageTable.is_open())
    {
      string headerP, headerM, headerA, headerF, headerD, headerA2;
      pageTable >> headerP >> headerM >> headerA >> headerF >> headerD >> headerA2;
      for (int j = 0; j < p.numberOfPages; j++)
      {
        PTE e;
        string p_str, m_str, a_str, f_str, d_str;
        pageTable >> p_str >> m_str >> a_str >> f_str >> d_str;
        e.P = stoi(p_str);
        e.M = stoi(m_str);
        e.A = stoi(a_str);
        e.frame = f_str;
        e.dArea = d_str;

        if (e.P == 1 && e.frame != "-")
        {
          int fNum = stoi(e.frame);
          ramFree[fNum] = false;
          fifoQ.push(fNum);
        }
        
        if (e.dArea != "-")
        {
          diskFree[stoi(e.dArea)] = false;
        }

        p.pageTable.push_back(e);
      }
    }

    processes.push_back(p);
  }

  // create log file where we will write our output to
  ofstream logFile("LOG.txt");

  int instN = 1;
  string pid, op, vAddyStr;

  // perform debug funtionality if debug flag is on
  if (debug)
  {
    for (size_t i = 0; i < processes.size(); i++)
    {
      cout << "pageTable_" << processes[i].pid << "\n";
      cout << "P M A Frame Disk Area\n";
      for (size_t j = 0; j < processes[i].pageTable.size(); j++)
      {
        PTE& e = processes[i].pageTable[j];
        cout << e.P << " " << e.M << " " << e.A << " " << e.frame << " " << e.dArea << "\n";
      }
    }
    cout << "RAM Contents:\nFrame Data\n";
    for (int i = 0; i < 8; i++)
    {
      cout << i;
      for (int j = 0; j < 16; j++)
      {
        cout << " " << ram[i][j];
      }
      cout << "\n";
    }
    cout << "Disk Swap Area:\nAddress Data\n";
    for (int i = 0; i < 32; i++)
    {
      cout << hexConversion(i, 2);
      for (int j = 0; j < 16; j++)
      {
        cout << " " << disk[i][j];
      }
      cout << "\n";
    }
  }
  
  // process every given instruction
  while (inFile >> pid >> op >> vAddyStr)
  {
    int vAddy = hexToInt(vAddyStr);
    int vpn = (vAddy >> 4) & 0xF; // get virtual page number
    int off = vAddy & 0xF; // get offset

    int pIdx = -1; // page index
    for (size_t i = 0; i < processes.size(); i++)
    {
      if (processes[i].pid == pid)
      {
        pIdx = i;
        break;
      }
    }

    if (pIdx != -1 && vpn < processes[pIdx].pageTable.size())
    {
      PTE& e = processes[pIdx].pageTable[vpn];
      
      string result = "";
      string pa = "--";
      string aStr = "--";
      string eStr = "--";
      string wbStr = "--";

      // protection fault
      if (e.A == 0)
      {
        result = "PROT_FAULT";
      }
      // page hit 
      else if (e.P == 1)
      {
        result = "hit";
        pa = hexConversion(stoi(e.frame) * 16 + off, 2);
        if (op == "WRITE")
        {
          e.M = 1;
        }
      }
      // page fault (miss)
      else
      {
        result = "PAGE_FAULT";

        if (e.dArea == "-")
        {
          for (int k = 0; k < 32; k++)
          {
            if (diskFree[k])
            {
              e.dArea = to_string(k);
              diskFree[k] = false;
              break;
            }
          }
        }

        // allocated frame
        int allocFrame = -1;
        // find available frame
        for (int k = 0; k < 8; k++)
        {
          if (ramFree[k])
          {
            allocFrame = k;
            break;
          }
        }

        // if available frame found, do htis
        if (allocFrame != -1)
        {
          aStr = "F" + to_string(allocFrame);
          ramFree[allocFrame] = false;
        }
        // if frame not found, perform page removal with fifo queue
        // by finding a victim
        else
        {
          int evictFrame = fifoQ.front();
          fifoQ.pop();
          eStr = "F" + to_string(evictFrame);
          allocFrame = evictFrame;
          aStr = "F" + to_string(allocFrame);

          for (size_t p = 0; p < processes.size(); p++)
          {
            bool foundVictim = false;
            for (size_t v = 0; v < processes[p].pageTable.size(); v++)
            {
              PTE& victim = processes[p].pageTable[v];
              if (victim.P == 1 && victim.frame == to_string(evictFrame))
              {
                victim.P = 0;
                if (victim.M == 1)
                {
                  wbStr = "y";
                  int dSlot = stoi(victim.dArea);
                  for (int k = 0; k < 16; k++)
                  {
                    disk[dSlot][k] = ram[evictFrame][k];
                  }
                }
                else
                {
                  wbStr = "n";
                }
                victim.frame = "-";
                foundVictim = true;
                break;
              }
            }
            if (foundVictim) break;
          }
        }

        int dSlot = stoi(e.dArea);
        for (int k = 0; k < 16; k++)
        {
          ram[allocFrame][k] = disk[dSlot][k];
        }

        // upate the page table
        e.P = 1;
        e.frame = to_string(allocFrame);
        fifoQ.push(allocFrame);

        pa = hexConversion(allocFrame * 16 + off, 2);

        // if operation is write, set modified bit 
        if (op == "WRITE")
        {
          e.M = 1;
        }
        else
        {
          e.M = 0;
        }
      }

      // write to log file the summary
      logFile << instN << " " << pid << " " << op << " " << vpn << " 0x" << uppercase << hex << off << dec
      << " | " << result << " | alloc=" << aStr << " evict=" << eStr << " wb=" << wbStr << " | PA=" << (pa == "--" ? "--" : "0x" + pa) << "\n";
      
      // if debug mode is on, print state after each operation
      if (debug)
      {
        cout << "\n(After Instruction " << instN << ")\n";
        cout << "pageTable_" << pid << "\n";
        cout << "P M A Frame Disk Area\n";
        for (size_t j = 0; j < processes[pIdx].pageTable.size(); j++)
        {
          PTE& eTemp = processes[pIdx].pageTable[j];
          cout << eTemp.P << " " << eTemp.M << " " << eTemp.A << " " << eTemp.frame << " " << eTemp.dArea << "\n";
        }
        cout << "RAM Contents:\nFrame Data\n";
        for (int i = 0; i < 8; i++)
        {
          cout << i;
          for (int j = 0; j < 16; j++)
          {
            cout << " " << ram[i][j];
          }
          cout << "\n";
        }
      }
    }

    // next instruction
    instN++;
  }
  
  logFile.close();

  // write final state of RAM
  ofstream rOut("RAM.new");
  rOut << "RAM Contents:\nFrame Data\n";
  // loop through all frames in RAM
  for (int i = 0; i < 8; i++)
  {
    rOut << i;
    for (int j = 0; j < 16; j++)
    {
      rOut << " " << ram[i][j];
    }
    rOut << "\n";
  }
  // close file 
  rOut.close();

   // write final state of Disk
  ofstream dOut("Disk.new");
  dOut << "Disk Swap Area:\nAddress Data\n";
  // loop through all of disk slots
  for (int i = 0; i < 32; i++)
  {
    dOut << hexConversion(i, 2);
    for (int j = 0; j < 16; j++)
    {
      dOut << " " << disk[i][j];
    }
    dOut << "\n";
  }
  // close file
  dOut.close();

  // write the page tables that updated for each process
  for (size_t i = 0; i < processes.size(); i++)
  {
    string ptOutFile = "pageTable_" + processes[i].pid + ".new";
    ofstream ptOut(ptOutFile);
    ptOut << "P M A Frame Disk Area\n";
    for (size_t j = 0; j < processes[i].pageTable.size(); j++)
    {
      PTE& e = processes[i].pageTable[j];
      ptOut << e.P << " " << e.M << " " << e.A << " " << e.frame << " " << e.dArea << "\n";
    }
    //close file
    ptOut.close();
  }

  return 0;
}