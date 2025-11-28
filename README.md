# Vector-Based NLP Engine in Pure C

## 📌 Overview
This project is a lightweight, dependency-free implementation of a **Vector Space Model** for Natural Language Processing (NLP), written entirely in **C**.

Unlike high-level abstractions found in Python (like LangChain or PyTorch), this engine manually handles:
* **Tokenization & One-Hot Encoding:** Converting raw text into high-dimensional binary vectors.
* **Serialization:** Storing learned embeddings in a custom structured file format.
* **Similarity Search:** Retrieving the most relevant answers using a position-based similarity metric.
* **Memory Management:** Heavy use of dynamic memory allocation (`malloc`/`realloc`) to handle variable-length datasets.

## 📂 Architecture

The project consists of two core components:

### 1. The Encoder (`encoder.c`)
This module acts as the "Trainer". It processes a raw Q&A dataset and transforms it into vector embeddings.
* **Dynamic Charset Generation:** Scans the dataset to build a unique character set map.
* **Vectorization:** Converts sentences into binary arrays (One-Hot Encoding per character position).
* **Padding:** Normalizes vector lengths for consistent matrix operations.
* **Output:** Generates `embeddings.txt`, a serialized vector database containing metadata and binary data.

### 2. The Inference Engine (`inference.c`)
This module acts as the "Chatbot" or search interface.
* **Vector Loading:** Parses the `embeddings.txt` to load the search space into memory.
* **Query Processing:** Converts user input into the same vector space defined by the encoder.
* **Similarity Metric:** Calculates the matching score between the user query vector and stored question vectors to find the nearest neighbor.
* **Decoding:** Reconstructs the binary answer vector back into human-readable text.

## 🚀 How to Run

### Prerequisites
* GCC Compiler
* Make sure you have a `dataset.txt` file in the same directory (format below).

### Setup Data
Create a `dataset.txt` file with the following format:
```text
Q: What is C?
A: A powerful general-purpose programming language.
---
Q: Who created C?
A: Dennis Ritchie.
---
