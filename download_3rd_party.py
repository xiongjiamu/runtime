import os
import re
import urllib.request
import ssl

def download_file(url, target_dir):
    filename = url.split('/')[-1]
    target_path = os.path.join(target_dir, filename)
    if os.path.exists(target_path):
        print(f"[{filename}] already exists, skipping.")
        return
    print(f"Downloading [{filename}] from {url} ...")
    try:
        # Avoid SSL certificate verification issues
        context = ssl._create_unverified_context()
        req = urllib.request.Request(url, headers={'User-Agent': 'Mozilla/5.0'})
        with urllib.request.urlopen(req, context=context, timeout=60) as response, open(target_path, 'wb') as out_file:
            data = response.read()
            out_file.write(data)
        print(f"Successfully downloaded [{filename}].")
    except Exception as e:
        print(f"Failed to download [{filename}]: {e}")

def main():
    target_dir = "third_party"
    if not os.path.exists(target_dir):
        os.makedirs(target_dir)
        print(f"Created directory: {target_dir}")

    readme_path = "README.md"
    urls = []
    
    # Extract URLs from README.md
    if os.path.exists(readme_path):
        with open(readme_path, "r", encoding="utf-8") as f:
            content = f.read()
        
        lines = content.split('\n')
        link_pattern = re.compile(r'\]\((https?://[^\)]+)\)')
        in_table = False
        for line in lines:
            if "| 开源软件" in line:
                in_table = True
            
            if in_table and '|' in line and '](' in line:
                m = link_pattern.search(line)
                if m:
                    url = m.group(1)
                    if url not in urls:
                        urls.append(url)
            elif in_table and line.strip() == "":
                # end of table
                in_table = False

    if not urls:
        print("No URLs found to download.")
        return

    print(f"Found {len(urls)} files to download.")
    for url in urls:
        download_file(url, target_dir)
        
    print(f"All downloads finished. Files are saved in '{target_dir}'.")

if __name__ == "__main__":
    main()
