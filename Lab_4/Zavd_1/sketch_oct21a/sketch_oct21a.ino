#include <Arduino.h>
#include <esp_system.h>
#include <vector>

// ==================== Структура для Binary Tree ====================
template <typename T>
struct Node {
  T value;
  Node* left;
  Node* right;
  Node(T v) : value(v), left(nullptr), right(nullptr) {}
};

// ==================== Функції для дерева ====================
template <typename T>
Node<T>* insert(Node<T>* root, T val) {
  if (!root) return new Node<T>(val);
  if (val < root->value) root->left = insert(root->left, val);
  else root->right = insert(root->right, val);
  return root;
}

template <typename T>
void inorder(Node<T>* root) {
  if (root) {
    inorder(root->left);
    inorder(root->right);
  }
}

// ==================== Швидке сортування ====================
template <typename T>
int partition(std::vector<T> &arr, int low, int high) {
  T pivot = arr[high];
  int i = low - 1;
  for (int j = low; j < high; j++) {
    if (arr[j] < pivot) {
      i++;
      std::swap(arr[i], arr[j]);
    }
  }
  std::swap(arr[i + 1], arr[high]);
  return i + 1;
}

template <typename T>
void quickSort(std::vector<T> &arr, int low, int high) {
  if (low < high) {
    int pi = partition(arr, low, high);
    quickSort(arr, low, pi - 1);
    quickSort(arr, pi + 1, high);
  }
}

// ==================== Вимір часу ====================
unsigned long measureQuickSort(const char* typeName, int size, int freqMHz) {
  setCpuFrequencyMhz(freqMHz);

  std::vector<int> arr(size);
  for (int i = 0; i < size; i++) arr[i] = random(0, 1000);

  unsigned long start = micros();
  quickSort(arr, 0, size - 1);
  unsigned long duration = micros() - start;

  Serial.printf("QuickSort [%s] Size=%d @%dMHz -> %lu us\n", typeName, size, freqMHz, duration);
  return duration;
}

template <typename T>
unsigned long measureBinaryTree(const char* typeName, int size, int freqMHz) {
  setCpuFrequencyMhz(freqMHz);
  Node<T>* root = nullptr;

  unsigned long start = micros();
  for (int i = 0; i < size; i++) {
    T val = (T)random(0, 1000);
    root = insert(root, val);
  }
  inorder(root);
  unsigned long duration = micros() - start;

  Serial.printf("BinaryTree [%s] Size=%d @%dMHz -> %lu us\n", typeName, size, freqMHz, duration);
  return duration;
}

// ==================== Основна програма ====================
void setup() {
  Serial.begin(115200);
  delay(2000);
  Serial.println("\n--- ESP32 Algorithm Benchmark ---");

  int freqs[] = {240, 160, 80, 40};
  int sizes[] = {50, 100, 500, 1000};

  for (int f = 0; f < 4; f++) {
    int freq = freqs[f];
    for (int s = 0; s < 4; s++) {
      int size = sizes[s];
      
      size_t before = ESP.getFreeHeap();
      unsigned long qtime = measureQuickSort("int", size, freq);
      size_t after = ESP.getFreeHeap();
      Serial.printf("Heap diff: %d bytes\n", (int)(before - after));

      unsigned long btime = measureBinaryTree<int>("int", size, freq);
      Serial.printf("Total Time: Sort=%lu us, Tree=%lu us\n\n", qtime, btime);
    }
  }
}

void loop() {}