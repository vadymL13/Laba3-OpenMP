#include <iostream>
#include <iomanip>
#include <sstream>
#include <vector>
#include <string>
#include <cstdlib>
#include <cmath>
#include <random>
#include <new>
#include <omp.h>
#include <windows.h>

using namespace std;

mt19937 gen(random_device{}());

const long long INF = 1000000000000LL;
const int MAX_RANDOM_N = 2000;

vector<int> threadList = { 2, 4, 8 };


// Захист вводу
int readInt(string text, int minValue, int maxValue) {
    while (true) {
        cout << text;
        string line;
        if (!getline(cin, line)) exit(0);
        try {
            size_t used;
            int value = stoi(line, &used);
            if (used != line.size()) throw 1;
            if (value < minValue || value > maxValue) {
                cout << "Помилка: число має бути від " << minValue << " до " << maxValue << endl;
                continue;
            }
            return value;
        }
        catch (...) {
            cout << "Помилка: введіть ціле число" << endl;
        }
    }
}

double readDouble(string text) {
    while (true) {
        cout << text;
        string line;
        if (!getline(cin, line)) exit(0);
        for (char& c : line)
            if (c == ',') c = '.';
        try {
            size_t used;
            double value = stod(line, &used);
            if (used != line.size()) throw 1;
            return value;
        }
        catch (...) {
            cout << "Помилка: введіть число (наприклад 2.5)" << endl;
        }
    }
}

void readThreads() {
    while (true) {
        cout << "Потоки через кому (наприклад 2,4,8): ";
        string line;
        if (!getline(cin, line)) exit(0);
        for (char& c : line)
            if (c == ',') c = ' ';
        istringstream in(line);
        vector<int> list;
        int x;
        bool bad = false;
        while (in >> x) {
            if (x < 1 || x > 64) {
                bad = true;
            }
            else {
                list.push_back(x);
            }
        }
        if (!in.eof()) bad = true;
        if (bad || list.empty()) {
            cout << "Помилка: введіть числа від 1 до 64 через кому" << endl;
            continue;
        }
        threadList = list;
        return;
    }
}


// Завдання 1

// C[i] = 1.2*A^3 - 0.9*A^2*B + 0.4*A*B - 0.2*B
double calcPoly(double a, double b) {
    return 1.2 * a * a * a - 0.9 * a * a * b + 0.4 * a * b - 0.2 * b;
}

double calcPolyPow(double a, double b) {
    return 1.2 * pow(a, 3) - 0.9 * pow(a, 2) * b + 0.4 * a * b - 0.2 * b;
}

void printFormula() {
    cout << "Формула: C[i] = 1.2 * A[i]^3 - 0.9 * A[i]^2 * B[i] + 0.4 * A[i] * B[i] - 0.2 * B[i]" << endl;
}

void fillArrays(vector<double>& A, vector<double>& B, vector<double>& C, int n) {
    A.assign(n, 0);
    B.assign(n, 0);
    C.assign(n, 0);
    for (int i = 0; i < n; i++) {
        A[i] = (gen() % 1001) / 100.0;
        B[i] = (gen() % 1001) / 100.0;
    }
}

void showArrays(vector<double>& A, vector<double>& B) {
    int k = readInt("Скільки елементів вивести (1..100): ", 1, 100);
    if (k > (int)A.size()) k = A.size();
    cout << fixed;
    printFormula();
    cout << "N = " << A.size() << endl;
    cout << setw(6) << "i" << setw(10) << "A[i]" << setw(10) << "B[i]" << setw(14) << "C[i]" << endl;
    for (int i = 0; i < k; i++)
        cout << setw(6) << i << setprecision(2) << setw(10) << A[i] << setw(10) << B[i]
        << setprecision(4) << setw(14) << calcPoly(A[i], B[i]) << endl;
}

void showSteps(double a, double b) {
    cout << fixed << setprecision(4);
    printFormula();
    cout << "A = " << a << ", B = " << b << endl;
    cout << "  1.2*A^3     = " << 1.2 * a * a * a << endl;
    cout << " -0.9*A^2*B   = " << -0.9 * a * a * b << endl;
    cout << "  0.4*A*B     = " << 0.4 * a * b << endl;
    cout << " -0.2*B       = " << -0.2 * b << endl;
    cout << "  C = " << calcPoly(a, b) << endl;
}

double sumSequential(vector<double>& A, vector<double>& B, vector<double>& C, double& timeSec) {
    int n = A.size();
    double sum = 0;
    double start = omp_get_wtime();
    for (int i = 0; i < n; i++) {
        C[i] = calcPoly(A[i], B[i]);
        sum += C[i];
    }
    timeSec = omp_get_wtime() - start;
    return sum;
}

double sumParallel(vector<double>& A, vector<double>& B, vector<double>& C, int threads, double& timeSec) {
    int n = A.size();
    double sum = 0;
    double start = omp_get_wtime();
#pragma omp parallel for num_threads(threads) reduction(+:sum)
    for (int i = 0; i < n; i++) {
        C[i] = calcPoly(A[i], B[i]);
        sum += C[i];
    }
    timeSec = omp_get_wtime() - start;
    return sum;
}

void runPolySum(vector<double>& A, vector<double>& B, vector<double>& C) {
    double timeSeq;
    double sumSeq = sumSequential(A, B, C, timeSeq);

    cout << fixed << setprecision(4);
    cout << endl;
    printFormula();
    cout << "N = " << A.size() << endl;
    cout << "Послідовна версія:  сума = " << sumSeq << ", час = " << timeSeq * 1000 << " мс" << endl;

    for (int i = 0; i < threadList.size(); i++) {
        double timePar;
        double sumPar = sumParallel(A, B, C, threadList[i], timePar);
        cout << "Паралельна, " << threadList[i] << " потоків:  сума = " << sumPar
            << ", час = " << timePar * 1000 << " мс" << endl;
        cout << "  Прискорення: " << timeSeq / timePar << endl;
    }
}

void comparePow(vector<double>& A, vector<double>& B) {
    int n = A.size();
    double sumMul = 0, sumPow = 0;

    double start = omp_get_wtime();
    for (int i = 0; i < n; i++)
        sumMul += calcPoly(A[i], B[i]);
    double timeMul = omp_get_wtime() - start;

    start = omp_get_wtime();
    for (int i = 0; i < n; i++)
        sumPow += calcPolyPow(A[i], B[i]);
    double timePow = omp_get_wtime() - start;

    cout << fixed << setprecision(4);
    cout << endl << "N = " << n << endl;
    cout << "Множення: сума = " << sumMul << ", час = " << timeMul * 1000 << " мс" << endl;
    cout << "pow:      сума = " << sumPow << ", час = " << timePow * 1000 << " мс" << endl;
    if (n < 10000) cout << "N мале, замір часу не показовий." << endl;
}

// Меню завдання 1
void task1(vector<double>& A, vector<double>& B, vector<double>& C, bool& hasArrays) {
    cout << endl << "=== Завдання 1: поліноми (варіант 19) ===" << endl;
    printFormula();
    cout << "1 - задати розмірність N (створити масиви A і B)" << endl
        << "2 - вивести перші k елементів A, B і C" << endl
        << "3 - розрахунок полінома по доданках для елемента i" << endl
        << "4 - розрахунок полінома для моїх A і B (ввести вручну)" << endl
        << "5 - сума поліномів: послідовно і паралельно" << endl
        << "6 - порівняння швидкості: множення і pow" << endl
        << "0 - назад (вибір завдання)" << endl;

    while (true) {
        int choice = readInt("Ваш вибір: ", 0, 6);

        if (choice == 0) break;
        if (choice == 1) {
            int n = readInt("Введіть N (від 10000 до 1000000): ", 10000, 9000000);
            fillArrays(A, B, C, n);
            hasArrays = true;
        }
        else if (choice == 4) {
            double a = readDouble("A = ");
            double b = readDouble("B = ");
            showSteps(a, b);
        }
        else if (!hasArrays) {
            cout << "Спочатку задайте N (пункт 1)!" << endl;
        }
        else if (choice == 2) {
            showArrays(A, B);
        }
        else if (choice == 3) {
            int i = readInt("Номер елемента i (від 0 до N-1): ", 0, (int)A.size() - 1);
            showSteps(A[i], B[i]);
        }
        else if (choice == 5) {
            runPolySum(A, B, C);
        }
        else {
            comparePow(A, B);
        }
    }
}


// Завдання 2
class Graph {
public:
    int n = 0;
    vector<vector<long long>> dist;
    vector<vector<int>> pathNext;
    vector<double> threadTimes;
    double totalTime = 0;

    // Захист вводу перевірка рядка матриці
    int readMatrixRow(string line, int i) {
        istringstream in(line);
        string word;
        vector<long long> row;
        while (in >> word) {
            if (word == "inf" || word == "INF") {
                row.push_back(INF);
            }
            else {
                try {
                    size_t used;
                    long long x = stoll(word, &used);
                    if (used != word.size() || x > 1000000 || x < -1000000) throw 1;
                    row.push_back(x);
                }
                catch (...) {
                    cout << "Помилка: '" << word << "' - це не число (для нескінченності -> inf)" << endl;
                    return 1;
                }
            }
        }
        if ((int)row.size() != n) {
            cout << "Помилка: у рядку " << row.size() << " елементів, а має бути " << n
                << " (матриця повинна бути квадратною)" << endl;
            return 2;
        }
        if (row[i] != 0) {
            cout << "Помилка: на головній діагоналі має бути 0" << endl;
            return 1;
        }
        dist[i] = row;
        return 0;
    }

    // Ручне введення матриці
    bool readMatrix() {
        n = readInt("Кількість вершин n (від 1 до 50): ", 1, 50);
        dist.assign(n, vector<long long>(n, 0));
        cout << "Вводьте матрицю по рядках (нескінченність - inf):" << endl;
        for (int i = 0; i < n; i++) {
            while (true) {
                cout << "Рядок " << i + 1 << ": ";
                string line;
                if (!getline(cin, line)) exit(0);
                int result = readMatrixRow(line, i);
                if (result == 0) break;
                if (result == 2) return false;
            }
        }
        return true;
    }

    // Генерація матриці розмірністю N
    void fillRandom(int size) {
        n = size;
        dist.assign(n, vector<long long>(n, INF));
        for (int i = 0; i < n; i++)
            for (int j = 0; j < n; j++) {
                if (i == j) dist[i][j] = 0;
                else if (gen() % 10 < 7) dist[i][j] = gen() % 20 + 1;
            }
    }

    void initNext() {
        pathNext.assign(n, vector<int>(n, -1));
        for (int i = 0; i < n; i++)
            for (int j = 0; j < n; j++)
                if (dist[i][j] < INF) pathNext[i][j] = j;
    }

    // Послідовний алгоритм
    void floydSequential() {
        initNext();
        double start = omp_get_wtime();
        for (int k = 0; k < n; k++)
            for (int i = 0; i < n; i++)
                for (int j = 0; j < n; j++)
                    if (dist[i][k] < INF && dist[k][j] < INF && dist[i][k] + dist[k][j] < dist[i][j]) {
                        dist[i][j] = dist[i][k] + dist[k][j];
                        pathNext[i][j] = pathNext[i][k];
                    }
        totalTime = omp_get_wtime() - start;
    }

    // Паралельний алгоритм
    void floydParallel(int threads) {
        initNext();
        threadTimes.assign(threads, 0.0);
        double start = omp_get_wtime();
#pragma omp parallel num_threads(threads)
        {
            int id = omp_get_thread_num();
            for (int k = 0; k < n; k++) {
                double t = omp_get_wtime();
#pragma omp for nowait
                for (int i = 0; i < n; i++)
                    for (int j = 0; j < n; j++)
                        if (dist[i][k] < INF && dist[k][j] < INF && dist[i][k] + dist[k][j] < dist[i][j]) {
                            dist[i][j] = dist[i][k] + dist[k][j];
                            pathNext[i][j] = pathNext[i][k];
                        }
                threadTimes[id] += omp_get_wtime() - t;
#pragma omp barrier
            }
        }
        totalTime = omp_get_wtime() - start;
    }

    // Від'ємний цикл
    bool hasNegativeCycle() {
        for (int i = 0; i < n; i++)
            if (dist[i][i] < 0) return true;
        return false;
    }

    // Виведення
    void printMatrix(vector<vector<long long>>& m) {
        for (int i = 0; i < n; i++) {
            for (int j = 0; j < n; j++) {
                if (m[i][j] >= INF) cout << setw(6) << "inf";
                else cout << setw(6) << m[i][j];
            }
            cout << endl;
        }
    }

    // Перша ітерація
    void firstIteration() {
        cout << endl << "Формула: d[i][j] = min( d[i][j], d[i][k] + d[k][j] )" << endl;
        if (n > 15) {
            cout << "Граф великий (n = " << n << "), матриці не виводимо." << endl;
            return;
        }
        vector<vector<long long>> m = dist;
        for (int i = 0; i < n; i++)
            for (int j = 0; j < n; j++)
                if (m[i][0] < INF && m[0][j] < INF && m[i][0] + m[0][j] < m[i][j])
                    m[i][j] = m[i][0] + m[0][j];
        cout << endl << "Початкова матриця:" << endl;
        printMatrix(dist);
        cout << endl << "Матриця після першої ітерації (k = 1):" << endl;
        printMatrix(m);
    }

    void printResult() {
        cout << endl << "Матриця мінімальних відстаней:" << endl;
        printMatrix(dist);
        cout << endl << "Матриця шляхів (наступна вершина на шляху з i в j):" << endl;
        for (int i = 0; i < n; i++) {
            for (int j = 0; j < n; j++) {
                if (pathNext[i][j] == -1) cout << setw(6) << "-";
                else cout << setw(6) << pathNext[i][j] + 1;
            }
            cout << endl;
        }
    }

    void printPath(int a, int b) {
        if (dist[a][b] >= INF) {
            cout << "Шляху з вершини " << a + 1 << " у вершину " << b + 1 << " не існує" << endl;
            return;
        }
        cout << "Мінімальна відстань: " << dist[a][b] << endl << "Шлях: " << a + 1;
        int current = a;
        while (current != b) {
            current = pathNext[current][b];
            cout << " -> " << current + 1;
        }
        cout << endl;
    }
};

void printParallelResult(Graph& g, int threads, Graph& seq) {
    cout << endl << "Паралельна версія, потоків: " << threads << endl;
    for (int i = 0; i < threads; i++)
        cout << "  потік " << i << ": " << g.threadTimes[i] * 1000 << " мс" << endl;
    cout << "  загальний час: " << g.totalTime * 1000 << " мс" << endl;
    double priskorenya = seq.totalTime / g.totalTime;
    cout << " Прискорення " << priskorenya << endl;
    cout << "  результат збігається з послідовним: " << (g.dist == seq.dist ? "так" : "НІ") << endl;
}

void runFloyd(Graph& original) {
    Graph seq = original;
    seq.floydSequential();

    if (seq.hasNegativeCycle()) {
        cout << "У графі є цикл від'ємної ваги - найкоротші шляхи не визначені!" << endl;
        return;
    }
    if (seq.n <= 15) seq.printResult();
    else cout << "Граф великий, матриці не виводимо." << endl;

    cout << fixed << setprecision(4);
    cout << endl << "Послідовна версія, час основного потоку: " << seq.totalTime * 1000 << " мс" << endl;
    for (int i = 0; i < threadList.size(); i++) {
        Graph par = original;
        par.floydParallel(threadList[i]);
        printParallelResult(par, threadList[i], seq);
    }
}

// Меню завдання 2
void task2(Graph& g, bool& hasGraph) {
    cout << endl << "=== Завдання 2: Флойд-Уоршелл ===" << endl;
    cout << "Формула: d[i][j] = min( d[i][j], d[i][k] + d[k][j] )" << endl;
    cout << "1 - ввести матрицю вручну" << endl
        << "2 - генерація матриці розмірністю N" << endl
        << "3 - перша ітерація алгоритму Флойда" << endl
        << "4 - шляхи для всіх пар вершин" << endl
        << "5 - шлях для однієї пари вершин" << endl
        << "6 - змінити потоки" << endl
        << "0 - назад (вибір завдання)" << endl;

    while (true) {
        int choice = readInt("Ваш вибір: ", 0, 6);

        if (choice == 0) break;
        if (choice == 1) {
            hasGraph = g.readMatrix();
            if (!hasGraph) cout << "Матрицю відхилено, введіть її знову." << endl;
        }
        else if (choice == 2) {
            int size = readInt("Розмірність N (від 2 до " + to_string(MAX_RANDOM_N) + "): ", 2, MAX_RANDOM_N);
            g.fillRandom(size);
            hasGraph = true;
            cout << "Матрицю розмірністю N = " << g.n << " згенеровано" << endl;
        }
        else if (choice == 6) {
            readThreads();
        }
        else if (!hasGraph) {
            cout << "Спочатку введіть або згенеруйте граф!" << endl;
        }
        else if (choice == 3) {
            g.firstIteration();
        }
        else if (choice == 4) {
            try {
                runFloyd(g);
            }
            catch (bad_alloc&) {
                cout << "Не вистачає пам'яті для цього розміру графа!" << endl;
            }
        }
        else {
            int from = readInt("Початкова вершина: ", 1, g.n) - 1;
            int to = readInt("Кінцева вершина: ", 1, g.n) - 1;
            Graph seq = g;
            seq.floydSequential();
            if (seq.hasNegativeCycle()) cout << "У графі є цикл від'ємної ваги - шлях не визначений!" << endl;
            else seq.printPath(from, to);
        }
    }
}


// Меню
int main() {
    SetConsoleOutputCP(1251);

    vector<double> A, B, C;
    bool hasArrays = false;
    Graph g;
    bool hasGraph = false;
    readThreads();

    cout << "Кількість потоків: ";
    for (int i = 0; i < threadList.size(); i++) {
        if (i > 0) cout << ", ";
        cout << threadList[i];
    }
    cout << endl;
    cout << endl << "1 - Завдання 1 (поліноми, варіант 19)" << endl;
    cout << "Формула: C[i] = 1.2 * A[i]^3 - 0.9 * A[i]^2 * B[i] + 0.4 * A[i] * B[i] - 0.2 * B[i]" << endl;
    cout << "2 - Завдання 2 (Флойд-Уоршелл)" << endl;
    cout << "Формула: d[i][j] = min( d[i][j], d[i][k] + d[k][j] )" << endl;
    cout << "0 - вихід" << endl;

    while (true) {
        int task = readInt("Введіть 1 або 2 (0 - вихід): ", 0, 2);

        if (task == 0) break;
        if (task == 1) task1(A, B, C, hasArrays);
        else task2(g, hasGraph);
    }
    return 0;
}
