#include <iostream>      // 输入输出流
#include <cmath>         // 数学函数库
#include <chrono>        // 高精度计时库
#include <queue>         // 队列库（包含优先队列）
#include <algorithm>     // 算法库（如std::swap）
#include <random>        // 随机数生成库
#include <iomanip>       // 输出格式控制（新增）
using namespace std;     // 使用标准命名空间

// 1. 生成用户数据函数
// 返回：一个动态分配的二维数组， [n个用户] 行 × [d个维度] 列
double** makeUsers(int n, int d) {
    // 创建核心输入数据数组的第一维（行指针数组）
    double** users = new double*[n];

    // 用于随机数生成
    random_device rd;                    
    mt19937 gen(rd());                    
    uniform_real_distribution<> dis(0.0, 1.0);  

    // 为每个用户初始化其兴趣向量
    for (int i = 0; i < n; i++) {
        users[i] = new double[d];
        for (int j = 0; j < d; j++) {     
            users[i][j] = dis(gen);
        }
    }
    return users;  
}

// 2. 释放用户数据内存
void freeUsers(double** users, int n) {
    for (int i = 0; i < n; i++) {  
        delete[] users[i];
    }
    delete[] users;
}

// 3. 计算余弦相似度
double cosSim(double* a, double* b, int d) {//a，b是两个对象，d是数组的维度
    double dot = 0.0;
    double na = 0.0;
    double nb = 0.0;

    for (int i = 0; i < d; i++) {  
        dot += a[i] * b[i];        
        na += a[i] * a[i];        
        nb += b[i] * b[i];         
    }

    if (na == 0 || nb == 0) return 0.0;
    return dot / (sqrt(na) * sqrt(nb));//根据公式进行计算
}

// 4. 基准算法：全排序
void baseline(int target, double** users, int n, int d, int k,
              int* result_ids, double* result_sims) {//ids数组记录了用户id，sims数组记录的用户与目标的相似度
    double* all_sims = new double[n-1];
    int* all_ids = new int[n-1];
    int count = 0;

    for (int i = 0; i < n; i++) {
        if (i == target) continue;
        all_sims[count] = cosSim(users[target], users[i], d);//计算相似度
        all_ids[count] = i;
        count++;
    }

    // 冒泡排序,从高到低
    for (int i = 0; i < count-1; i++) {
        for (int j = 0; j < count-i-1; j++) {
            if (all_sims[j] < all_sims[j+1]) {  
                // 交换相似度
                double temp_sim = all_sims[j];
                all_sims[j] = all_sims[j+1];
                all_sims[j+1] = temp_sim;
                // 交换ID
                int temp_id = all_ids[j];
                all_ids[j] = all_ids[j+1];
                all_ids[j+1] = temp_id;
            }
        }
    }
    
    int limit = (k < count) ? k : count;
    for (int i = 0; i < limit; i++) {
        result_ids[i] = all_ids[i];
        result_sims[i] = all_sims[i];
    }
    
    delete[] all_sims;
    delete[] all_ids;
}

// 5. 优化算法：最小堆Top-K
void improveline(int target, double** users, int n, int d, int k,
               int* result_ids, double* result_sims) {
    if (k <= 0) return;//使用堆的思路，将前k个相似度高的添加进堆

    double* heap_sims = new double[k];
    int* heap_ids = new int[k];
    int heap_size = 0;//heap就是用于操作的数组

    for (int i = 0; i < n; i++) {
        if (i == target) continue;

        double sim = cosSim(users[target], users[i], d);

        if (heap_size < k) {//堆没满就可以继续添加，并确保堆顶的数是最小的
            heap_sims[heap_size] = sim;
            heap_ids[heap_size] = i;
            
            int idx = heap_size;
            while (idx > 0 && heap_sims[idx] < heap_sims[(idx-1)/2]) {
                swap(heap_sims[idx], heap_sims[(idx-1)/2]);
                swap(heap_ids[idx], heap_ids[(idx-1)/2]);
                idx = (idx-1)/2;
            }
            heap_size++;
        }
        else if (sim > heap_sims[0]) {//比堆顶的数还大，就可以把堆顶挤掉
            heap_sims[0] = sim;
            heap_ids[0] = i;
            
            int idx = 0;
            while (true) {
                int smallest = idx;
                int left = 2*idx + 1;
                int right = 2*idx + 2;

                if (left < k && heap_sims[left] < heap_sims[smallest])
                    smallest = left;
                if (right < k && heap_sims[right] < heap_sims[smallest])
                    smallest = right;

                if (smallest != idx) {
                    swap(heap_sims[idx], heap_sims[smallest]);
                    swap(heap_ids[idx], heap_ids[smallest]);
                    idx = smallest;
                } else {
                    break;
                }
            }
        }
    }

    for (int i = 0; i < heap_size; i++) {
        result_ids[i] = heap_ids[i];
        result_sims[i] = heap_sims[i];
    }

    // 对输出数组进行简单选择排序（从大到小）
    for (int i = 0; i < heap_size-1; i++) {
        int max_idx = i;
        for (int j = i+1; j < heap_size; j++) {
            if (result_sims[j] > result_sims[max_idx]) {
                max_idx = j;
            }
        }
        if (max_idx != i) {
            swap(result_sims[i], result_sims[max_idx]);
            swap(result_ids[i], result_ids[max_idx]);
        }
    }

    delete[] heap_sims;
    delete[] heap_ids;
}

// 6. 性能测试函数
void test() {
    int d = 50;
    int target = 0;

    cout << "测试不同用户数量n (k=10):" << endl;
    cout << "n\t基准(ms)\t优化(ms)\t加速比" << endl;
    cout << "----------------------------------------" << endl;

    int n_list[] = {100, 500, 1000, 2000, 5000, 10000};
    int list_size = 6;

    for (int idx = 0; idx < list_size; idx++) {
        int n = n_list[idx];
        double** users = makeUsers(n, d);
        int k = 10;

        int* r1_ids = new int[k];
        double* r1_sims = new double[k];
        int* r2_ids = new int[k];
        double* r2_sims = new double[k];

        auto start = chrono::high_resolution_clock::now();
        baseline(target, users, n, d, k, r1_ids, r1_sims);
        auto end = chrono::high_resolution_clock::now();
        double t1 = chrono::duration<double, milli>(end - start).count();

        start = chrono::high_resolution_clock::now();
        improveline(target, users, n, d, k, r2_ids, r2_sims);
        end = chrono::high_resolution_clock::now();
        double t2 = chrono::duration<double, milli>(end - start).count();

        bool ok = true;
        for (int i = 0; i < k; i++) {
            if (r1_ids[i] != r2_ids[i]) {
                ok = false;
                break;
            }
        }

        // 修正的输出语句
        cout << n << "\t" << fixed << setprecision(3) << t1 
             << "\t\t" << t2 << "\t\t" << (t1/t2);
        cout << (ok ? " true" : " false") << endl;  // 修正这里

        delete[] r1_ids;
        delete[] r1_sims;
        delete[] r2_ids;
        delete[] r2_sims;
        freeUsers(users, n);
    }

    cout << "\n测试不同k值 (n=10000):" << endl;
    cout << "k\t基准(ms)\t优化(ms)" << endl;
    cout << "----------------------------------------" << endl;

    int n = 10000;
    double** users = makeUsers(n, d);
    int k_list[] = {1, 5, 10, 20, 50, 100};
    int k_list_size = 6;

    for (int idx = 0; idx < k_list_size; idx++) {
        int k = k_list[idx];

        int* r1_ids = new int[k];
        double* r1_sims = new double[k];
        int* r2_ids = new int[k];
        double* r2_sims = new double[k];

        auto start = chrono::high_resolution_clock::now();
        baseline(target, users, n, d, k, r1_ids, r1_sims);
        auto end = chrono::high_resolution_clock::now();
        double t1 = chrono::duration<double, milli>(end - start).count();

        start = chrono::high_resolution_clock::now();
        improveline(target, users, n, d, k, r2_ids, r2_sims);
        end = chrono::high_resolution_clock::now();
        double t2 = chrono::duration<double, milli>(end - start).count();

        cout << k << "\t" << fixed << setprecision(3) << t1 
             << "\t\t" << t2 << endl;

        delete[] r1_ids;
        delete[] r1_sims;
        delete[] r2_ids;
        delete[] r2_sims;
    }

    freeUsers(users, n);
}

int main() {
    cout << "推荐系统算法实验 - 二维数组版本" << endl;
    cout << "=================================" << endl;

    test();

    cout << "\n小规模验证 (n=10, d=5, k=3):" << endl;
    int n = 10, d = 5, k = 3;
    double** users = makeUsers(n, d);

    int* r1_ids = new int[k];
    double* r1_sims = new double[k];
    int* r2_ids = new int[k];
    double* r2_sims = new double[k];

    baseline(0, users, n, d, k, r1_ids, r1_sims);
    improveline(0, users, n, d, k, r2_ids, r2_sims);

    cout << "基准算法结果: ";
    for (int i = 0; i < k; i++) {
        if (r1_ids[i] != -1)
            cout << r1_ids[i] << "(" << fixed << setprecision(3) << r1_sims[i] << ") ";
    }
    cout << endl;

    cout << "优化算法结果: ";
    for (int i = 0; i < k; i++) {
        if (r2_ids[i] != -1)
            cout << r2_ids[i] << "(" << fixed << setprecision(3) << r2_sims[i] << ") ";
    }
    cout << endl;

    bool ok = true;
    for (int i = 0; i < k; i++) {
        if (r1_ids[i] != r2_ids[i]) {
            ok = false;
            break;
        }
    }
    cout << (ok ? " 结果一致" : " 结果不一致") << endl;

    delete[] r1_ids;
    delete[] r1_sims;
    delete[] r2_ids;
    delete[] r2_sims;
    freeUsers(users, n);

    return 0;
}