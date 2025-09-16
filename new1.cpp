#define STB_IMAGE_IMPLEMENTATION
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "stb_image.h"
#include "stb_image_write.h"

#include <bits/stdc++.h>
using namespace std;

struct VectorBlock {
    vector<int> values;
};

// Euclidean distance
double distanceVec(const VectorBlock &a, const VectorBlock &b) {
    double d = 0;
    for (size_t i = 0; i < a.values.size(); i++) {
        double diff = a.values[i] - b.values[i];
        d += diff * diff;
    }
    return sqrt(d);
}

VectorBlock averageVector(const vector<VectorBlock> &cluster) {
    int dim = cluster[0].values.size();
    VectorBlock avg;
    avg.values.assign(dim, 0);
    for (auto &vec : cluster) {
        for (int i = 0; i < dim; i++)
            avg.values[i] += vec.values[i];
    }
    for (int i = 0; i < dim; i++)
        avg.values[i] /= cluster.size();
    return avg;
}

vector<VectorBlock> buildCodebook(vector<VectorBlock> &blocks, int codebookSize) {
    vector<VectorBlock> codebook;
    for (int i = 0; i < codebookSize; i++)
        codebook.push_back(blocks[rand() % blocks.size()]);

    bool changed = true;
    while (changed) {
        changed = false;
        vector<vector<VectorBlock>> clusters(codebookSize);

        for (auto &block : blocks) {
            int bestIdx = 0;
            double bestDist = 1e18;
            for (int i = 0; i < codebookSize; i++) {
                double d = distanceVec(block, codebook[i]);
                if (d < bestDist) {
                    bestDist = d;
                    bestIdx = i;
                }
            }
            clusters[bestIdx].push_back(block);
        }

        for (int i = 0; i < codebookSize; i++) {
            if (!clusters[i].empty()) {
                VectorBlock newVec = averageVector(clusters[i]);
                if (distanceVec(newVec, codebook[i]) > 1e-6)
                    changed = true;
                codebook[i] = newVec;
            }
        }
    }
    return codebook;
}

int main() {
    srand(time(0));

    // ===== Step 1: Load input image (PNG/JPEG) =====
    int width, height, channels;
    unsigned char *img = stbi_load("input.png", &width, &height, &channels, 3); // force RGB
    if (!img) {
        cerr << "Failed to load image\n";
        return -1;
    }
    cout << "Loaded image: " << width << "x" << height << " Channels=" << channels << "\n";

    // Convert to grayscale
    vector<int> gray(width * height);
    for (int i = 0; i < width * height; i++) {
        int r = img[i * 3 + 0];
        int g = img[i * 3 + 1];
        int b = img[i * 3 + 2];
        gray[i] = (r + g + b) / 3;
    }
    stbi_image_free(img);

    // ===== Step 2: Divide into blocks =====
    int blockSize = 2;
    vector<VectorBlock> blocks;
    for (int i = 0; i < height; i += blockSize) {
        for (int j = 0; j < width; j += blockSize) {
            VectorBlock b;
            for (int x = 0; x < blockSize; x++) {
                for (int y = 0; y < blockSize; y++) {
                    int row = i + x, col = j + y;
                    if (row < height && col < width)
                        b.values.push_back(gray[row * width + col]);
                    else
                        b.values.push_back(0);
                }
            }
            blocks.push_back(b);
        }
    }

    // ===== Step 3: Build codebook =====
    int codebookSize = 64;
    vector<VectorBlock> codebook = buildCodebook(blocks, codebookSize);

    // ===== Step 4: Encode and reconstruct =====
    vector<int> reconstructed(width * height, 0);
    int idx = 0;
    for (int i = 0; i < height; i += blockSize) {
        for (int j = 0; j < width; j += blockSize) {
            VectorBlock block = blocks[idx++];
            int bestIdx = 0;
            double bestDist = 1e18;
            for (int k = 0; k < codebookSize; k++) {
                double d = distanceVec(block, codebook[k]);
                if (d < bestDist) {
                    bestDist = d;
                    bestIdx = k;
                }
            }
            VectorBlock chosen = codebook[bestIdx];
            int p = 0;
            for (int x = 0; x < blockSize; x++) {
                for (int y = 0; y < blockSize; y++) {
                    int row = i + x, col = j + y;
                    if (row < height && col < width)
                        reconstructed[row * width + col] = chosen.values[p];
                    p++;
                }
            }
        }
    }

    // ===== Step 5: Save output as PNG =====
    vector<unsigned char> outImg(width * height * 3);
    for (int i = 0; i < width * height; i++) {
        outImg[i * 3 + 0] = reconstructed[i];
        outImg[i * 3 + 1] = reconstructed[i];
        outImg[i * 3 + 2] = reconstructed[i];
    }
    stbi_write_png("output.png", width, height, 3, outImg.data(), width * 3);

    cout << "Compressed image saved as output.png\n";
    return 0;
}
