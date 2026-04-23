from setuptools import setup

package_name = "link_assurance_visualization"

setup(
    name=package_name,
    version="0.1.0",
    packages=[package_name],
    data_files=[
        ("share/ament_index/resource_index/packages", ["resource/" + package_name]),
        ("share/" + package_name, ["package.xml"]),
        ("share/" + package_name + "/launch", ["launch/visualization.launch.py"]),
    ],
    install_requires=["setuptools"],
    tests_require=['pytest'],
    zip_safe=True,
    maintainer="Marco Wallner",
    maintainer_email="marco.wallner@ait.ac.at",
    description="Foxglove-oriented topic summarization for link assurance demos.",
    license="Apache-2.0",
    entry_points={
        "console_scripts": [
            "link_assurance_summary = link_assurance_visualization.summary_node:main",
        ],
    },
)
